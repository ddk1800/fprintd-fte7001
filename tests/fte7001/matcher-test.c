/* matcher-test.c — fte7001-matcher 离线回归测试（零依赖，可直接编译运行）
 *
 * 夹具 tests/matcher-fixture.h 为纯合成纹理（正弦脊线+暗点+噪声，见该文件
 * 头注释），不含任何真实指纹数据。期望值由 tools/kp-matcher-prototype.py
 * 在相同字节上算出（Python 原型与 C 移植的"同图同分"契约）。
 *
 * 断言：
 *   1) 同图自比 = 100.0（确定性/随机流契约）
 *   2) 45 对"同指"全部 ≥ FT9338_MATCH_THRESHOLD（现 5.0；实测 min 16.1）
 *   3) 50 对"异指"全部 < FT9338_MATCH_THRESHOLD（现 5.0；实测 max 2.1）
 *   4) 重复打分逐位一致（RANSAC 随机流固定）
 *
 * 编译运行：
 *   cc -O2 -I tests -I driver tests/matcher-test.c driver/fte7001-matcher.c -lm \
 *     -o /tmp/matcher-test && /tmp/matcher-test
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fte7001-matcher.h"
#include "matcher-fixture.h"

static int n_fail = 0;

static void
check (int cond, const char *what)
{
  printf ("  [%s] %s\n", cond ? "PASS" : "FAIL", what);
  if (!cond)
    n_fail++;
}

static float
score_frames (const unsigned char *a, const unsigned char *b)
{
  Fte7001Frame fa, fb;
  Fte7001FeatureSet fsa, fsb;
  float s;

  memcpy (fa.pixels, a, FT9338_IMG_SIZE);
  memcpy (fb.pixels, b, FT9338_IMG_SIZE);
  fsa = fte7001_feature_extract (&fa);
  fsb = fte7001_feature_extract (&fb);
  s = fte7001_match_score (&fsa, &fsb);
  fte7001_feature_set_free (&fsa);
  fte7001_feature_set_free (&fsb);
  return s;
}

static float
score_template_uncached (const Fte7001Frame *frames, size_t n_frames,
                         const Fte7001Frame *probe)
{
  Fte7001FeatureSet probe_fs = fte7001_feature_extract (probe);
  float best = 0.0f;

  for (size_t i = 0; i < n_frames; i++)
    {
      Fte7001FeatureSet template_fs = fte7001_feature_extract (&frames[i]);
      float score = fte7001_match_score (&template_fs, &probe_fs);

      if (score > best)
        best = score;
      fte7001_feature_set_free (&template_fs);
    }
  fte7001_feature_set_free (&probe_fs);
  return best;
}

static void
test_feature_cache (void)
{
  Fte7001Frame frames[9], changed[9], probe;
  Fte7001FeatureCache cache = { 0 };
  const Fte7001FeatureSet *sets;
  bool cache_hit = false;
  float expected, cached;

  for (size_t i = 0; i < 9; i++)
    memcpy (frames[i].pixels, FIXTURE_SAME[i], FT9338_IMG_SIZE);
  memcpy (&probe, &FIXTURE_SAME[9], sizeof (probe));
  memcpy (changed, frames, sizeof (frames));
  memcpy (changed[0].pixels, FIXTURE_DIFF[0], FT9338_IMG_SIZE);

  expected = score_template_uncached (frames, 9, &probe);
  sets = fte7001_feature_cache_get (&cache, frames, 9, &cache_hit);
  check (sets != NULL && !cache_hit, "first template use builds feature cache");
  if (sets)
    {
      Fte7001FeatureSet probe_fs = fte7001_feature_extract (&probe);
      cached = 0.0f;
      for (size_t i = 0; i < 9; i++)
        {
          float score = fte7001_match_score (&sets[i], &probe_fs);
          if (score > cached)
            cached = score;
        }
      fte7001_feature_set_free (&probe_fs);
      check (cached == expected, "cached and uncached scores are identical");
    }

  cache_hit = false;
  check (fte7001_feature_cache_get (&cache, frames, 9, &cache_hit) == sets &&
         cache_hit, "identical template reuses cached feature sets");

  cache_hit = true;
  sets = fte7001_feature_cache_get (&cache, changed, 9, &cache_hit);
  check (sets != NULL && !cache_hit,
         "changed template invalidates cached feature sets");
  fte7001_feature_cache_clear (&cache);
}

static void
test_feature_serialization (void)
{
  Fte7001Frame frames[3], probe;
  Fte7001FeatureSet *sets = calloc (3, sizeof (*sets));
  Fte7001FeatureSet *decoded = NULL;
  uint8_t *wire = NULL;
  size_t wire_len = 0, decoded_n = 0, consumed = 0;
  float original = 0.0f, restored = 0.0f;
  bool ok;

  for (size_t i = 0; i < 3; i++)
    {
      memcpy (frames[i].pixels, FIXTURE_SAME[i], FT9338_IMG_SIZE);
      sets[i] = fte7001_feature_extract (&frames[i]);
    }
  memcpy (&probe, &FIXTURE_SAME[9], sizeof (probe));
  Fte7001FeatureSet probe_fs = fte7001_feature_extract (&probe);
  for (size_t i = 0; i < 3; i++)
    {
      float score = fte7001_match_score (&sets[i], &probe_fs);
      if (score > original)
        original = score;
    }

  ok = fte7001_feature_sets_serialize (sets, 3, &wire, &wire_len);
  check (ok && wire != NULL && wire_len > 3,
         "feature sets serialize into a bounded wire payload");
  if (ok)
    ok = fte7001_feature_sets_deserialize (wire, wire_len, &decoded,
                                           &decoded_n, &consumed);
  check (ok && decoded_n == 3 && consumed == wire_len,
         "serialized feature sets round-trip with exact length");
  if (ok && decoded_n == 3)
    for (size_t i = 0; i < decoded_n; i++)
      {
        float score = fte7001_match_score (&decoded[i], &probe_fs);
        if (score > restored)
          restored = score;
      }
  check (ok && restored == original,
         "serialized features preserve the exact match score");

  if (wire && wire_len > 0)
    {
      Fte7001FeatureSet *bad = NULL;
      size_t bad_n = 0, bad_consumed = 0;
      check (!fte7001_feature_sets_deserialize (wire, wire_len - 1, &bad,
                                                &bad_n, &bad_consumed),
             "truncated feature payload is rejected");
      fte7001_feature_sets_free (bad, bad_n);
    }
  fte7001_feature_sets_free (decoded, decoded_n);
  fte7001_feature_sets_free (sets, 3);
  fte7001_feature_set_free (&probe_fs);
  free (wire);
}

int
main (void)
{
  int i, j;
  int same_ok = 1, diff_ok = 1;
  float same_min = 1e9f, diff_max = -1e9f;

  printf ("== matcher 离线回归（合成夹具，阈值 %.1f）==\n",
          FT9338_MATCH_THRESHOLD);
  test_feature_cache ();
  test_feature_serialization ();

  /* 1) 同图自比 */
  {
    float s = score_frames (FIXTURE_SAME[0], FIXTURE_SAME[0]);
    char what[128];
    snprintf (what, sizeof (what), "自比 s00×s00 = %.1f（期望 100.0）", s);
    check (s == 100.0f, what);
  }

  /* 4) 确定性：同一对打分两次逐位一致 */
  {
    float s1 = score_frames (FIXTURE_SAME[3], FIXTURE_SAME[7]);
    float s2 = score_frames (FIXTURE_SAME[3], FIXTURE_SAME[7]);
    char what[128];
    snprintf (what, sizeof (what), "重复打分一致（%.2f vs %.2f）", s1, s2);
    check (s1 == s2, what);
  }

  /* 2) 同指 45 对全部命中 */
  for (i = 0; i < FIXTURE_SAME_COUNT; i++)
    for (j = i + 1; j < FIXTURE_SAME_COUNT; j++)
      {
        float s = score_frames (FIXTURE_SAME[i], FIXTURE_SAME[j]);
        if (s < same_min)
          same_min = s;
        if (s < FT9338_MATCH_THRESHOLD)
          {
            printf ("    同指漏报: s%02d×s%02d = %.2f\n", i, j, s);
            same_ok = 0;
          }
      }
  {
    char what[128];
    snprintf (what, sizeof (what), "同指 45 对全部 ≥ 阈值（min %.1f）",
              same_min);
    check (same_ok, what);
  }

  /* 3) 异指 50 对全部拒绝 */
  for (i = 0; i < FIXTURE_SAME_COUNT; i++)
    for (j = 0; j < FIXTURE_DIFF_COUNT; j++)
      {
        float s = score_frames (FIXTURE_SAME[i], FIXTURE_DIFF[j]);
        if (s > diff_max)
          diff_max = s;
        if (s >= FT9338_MATCH_THRESHOLD)
          {
            printf ("    异指误识: s%02d×d%02d = %.2f\n", i, j, s);
            diff_ok = 0;
          }
      }
  {
    char what[128];
    snprintf (what, sizeof (what), "异指 50 对全部 < 阈值（max %.1f）",
              diff_max);
    check (diff_ok, what);
  }

  printf ("== %s ==\n", n_fail == 0 ? "全部通过" : "存在失败项");
  return n_fail == 0 ? 0 : 1;
}
