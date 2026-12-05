#pragma once

#include <glib.h>

G_BEGIN_DECLS

gboolean fte7001_firmware_load (const gchar  *path,
                                gsize         expected_size,
                                const gchar  *expected_sha256,
                                guint8      **payload,
                                gsize        *payload_size,
                                GError      **error);
void fte7001_firmware_free (guint8 *payload,
                            gsize   payload_size);

G_END_DECLS
