#include "fte7001-firmware.h"

#include <glib.h>
#include <string.h>

#define TEST_SHA256 "2cf24dba5fb0a30e26e83b2ac5b9e29e1b161e5c1fa7425e73043362938b9824"

static gchar *test_dir;

static void
write_fixture (const gchar *name, const guint8 *data, gsize length)
{
  g_autofree gchar *path = g_build_filename (test_dir, name, NULL);
  g_autoptr (GError) error = NULL;

  g_assert_true (g_file_set_contents (path, (const gchar *) data, length, &error));
  g_assert_no_error (error);
}

static void
test_valid_payload (void)
{
  static const guint8 expected[] = "hello";
  g_autofree gchar *path = g_build_filename (test_dir, "valid.bin", NULL);
  g_autoptr (GError) error = NULL;
  guint8 *payload = NULL;
  gsize length = 0;

  write_fixture ("valid.bin", expected, sizeof (expected) - 1);
  g_assert_true (fte7001_firmware_load (path, sizeof (expected) - 1,
                                        TEST_SHA256, &payload, &length, &error));
  g_assert_no_error (error);
  g_assert_cmpuint (length, ==, sizeof (expected) - 1);
  g_assert_cmpmem (payload, length, expected, sizeof (expected) - 1);
  fte7001_firmware_free (payload, length);
}

static void
test_rejects_wrong_digest (void)
{
  static const guint8 wrong[] = "jello";
  g_autofree gchar *path = g_build_filename (test_dir, "wrong-digest.bin", NULL);
  g_autoptr (GError) error = NULL;
  guint8 *payload = NULL;
  gsize length = 0;

  write_fixture ("wrong-digest.bin", wrong, sizeof (wrong) - 1);
  g_assert_false (fte7001_firmware_load (path, sizeof (wrong) - 1,
                                         TEST_SHA256, &payload, &length, &error));
  g_assert_null (payload);
  g_assert_cmpuint (length, ==, 0);
  g_assert_error (error, G_FILE_ERROR, G_FILE_ERROR_INVAL);
}

static void
test_rejects_wrong_size (void)
{
  static const guint8 short_data[] = "hell";
  g_autofree gchar *path = g_build_filename (test_dir, "wrong-size.bin", NULL);
  g_autoptr (GError) error = NULL;
  guint8 *payload = NULL;
  gsize length = 0;

  write_fixture ("wrong-size.bin", short_data, sizeof (short_data) - 1);
  g_assert_false (fte7001_firmware_load (path, 5, TEST_SHA256,
                                         &payload, &length, &error));
  g_assert_null (payload);
  g_assert_cmpuint (length, ==, 0);
  g_assert_error (error, G_FILE_ERROR, G_FILE_ERROR_INVAL);
}

static void
test_rejects_missing_file (void)
{
  g_autofree gchar *path = g_build_filename (test_dir, "missing.bin", NULL);
  g_autoptr (GError) error = NULL;
  guint8 *payload = NULL;
  gsize length = 0;

  g_assert_false (fte7001_firmware_load (path, 5, TEST_SHA256,
                                         &payload, &length, &error));
  g_assert_null (payload);
  g_assert_cmpuint (length, ==, 0);
  g_assert_error (error, G_FILE_ERROR, G_FILE_ERROR_NOENT);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  test_dir = g_dir_make_tmp ("fte7001-fw-test-XXXXXX", NULL);
  g_assert_nonnull (test_dir);

  g_test_add_func ("/firmware/valid-payload", test_valid_payload);
  g_test_add_func ("/firmware/rejects-wrong-digest", test_rejects_wrong_digest);
  g_test_add_func ("/firmware/rejects-wrong-size", test_rejects_wrong_size);
  g_test_add_func ("/firmware/rejects-missing-file", test_rejects_missing_file);
  return g_test_run ();
}
