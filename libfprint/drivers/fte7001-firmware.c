#include "fte7001-firmware.h"

#include <string.h>

#define FTE7001_FIRMWARE_ERROR G_FILE_ERROR

static void
wipe_payload (guint8 *payload,
             gsize   payload_size)
{
  volatile guint8 *p = payload;

  while (payload_size-- > 0)
    *p++ = 0;
}

gboolean
fte7001_firmware_load (const gchar  *path,
                       gsize         expected_size,
                       const gchar  *expected_sha256,
                       guint8      **payload,
                       gsize        *payload_size,
                       GError      **error)
{
  g_autofree gchar *contents = NULL;
  g_autofree gchar *digest = NULL;
  gsize contents_size = 0;

  g_return_val_if_fail (payload != NULL, FALSE);
  g_return_val_if_fail (payload_size != NULL, FALSE);
  *payload = NULL;
  *payload_size = 0;

  if (!path || !expected_sha256 || strlen (expected_sha256) != 64)
    {
      g_set_error_literal (error, FTE7001_FIRMWARE_ERROR, G_FILE_ERROR_INVAL,
                           "Invalid firmware path or expected SHA-256");
      return FALSE;
    }

  if (!g_file_get_contents (path, &contents, &contents_size, error))
    return FALSE;

  if (contents_size != expected_size)
    {
      g_set_error (error, FTE7001_FIRMWARE_ERROR, G_FILE_ERROR_INVAL,
                   "Firmware size mismatch: expected %" G_GSIZE_FORMAT
                   " bytes, got %" G_GSIZE_FORMAT,
                   expected_size, contents_size);
      wipe_payload ((guint8 *) contents, contents_size);
      return FALSE;
    }

  digest = g_compute_checksum_for_data (G_CHECKSUM_SHA256,
                                        (const guchar *) contents,
                                        contents_size);
  if (g_ascii_strcasecmp (digest, expected_sha256) != 0)
    {
      g_set_error_literal (error, FTE7001_FIRMWARE_ERROR, G_FILE_ERROR_INVAL,
                           "Firmware SHA-256 mismatch; refusing unknown image");
      wipe_payload ((guint8 *) contents, contents_size);
      return FALSE;
    }

  *payload = (guint8 *) g_steal_pointer (&contents);
  *payload_size = contents_size;
  return TRUE;
}

void
fte7001_firmware_free (guint8 *payload,
                       gsize   payload_size)
{
  if (!payload)
    return;

  wipe_payload (payload, payload_size);
  g_free (payload);
}
