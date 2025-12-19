/* GStreamer
 * Copyright (C) 2008 Wim Taymans <wim.taymans at gmail.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 51 Franklin St, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include <gst/gst.h>
#include <gio/gio.h>

#include <gst/rtsp-server/rtsp-server.h>

#define DEFAULT_RTSP_PORT "8554"
#define DEFAULT_DISABLE_RTCP FALSE

static char *port = (char *) DEFAULT_RTSP_PORT;
static gboolean disable_rtcp = DEFAULT_DISABLE_RTCP;
static gboolean enable_tls = FALSE;
static char *cert_file = NULL;

static GOptionEntry entries[] = {
  {"port", 'p', 0, G_OPTION_ARG_STRING, &port,
      "Port to listen on (default: " DEFAULT_RTSP_PORT ")", "PORT"},
  {"disable-rtcp", '\0', 0, G_OPTION_ARG_NONE, &disable_rtcp,
      "Whether RTCP should be disabled (default false)", NULL},
  {"enable-tls", '\0', 0, G_OPTION_ARG_NONE, &enable_tls,
      "Enable RTSPS (RTSP over TLS)", NULL},
  {"cert-file", '\0', 0, G_OPTION_ARG_STRING, &cert_file,
      "Certificate file (PEM format) for TLS", "FILE"},
  {NULL}
};

int
main (int argc, char *argv[])
{
  GMainLoop *loop;
  GstRTSPServer *server;
  GstRTSPMountPoints *mounts;
  GstRTSPMediaFactory *factory;
  GstRTSPAuth *auth;
  GstRTSPToken *token;
  GTlsCertificate *cert;
  GOptionContext *optctx;
  GError *error = NULL;

  optctx = g_option_context_new ("<launch line> - Test RTSP Server, Launch\n\n"
      "Example: \"( videotestsrc ! x264enc ! rtph264pay name=pay0 pt=96 )\"");
  g_option_context_add_main_entries (optctx, entries, NULL);
  g_option_context_add_group (optctx, gst_init_get_option_group ());
  if (!g_option_context_parse (optctx, &argc, &argv, &error)) {
    g_printerr ("Error parsing options: %s\n", error->message);
    g_option_context_free (optctx);
    g_clear_error (&error);
    return -1;
  }
  g_option_context_free (optctx);

  if (argc < 2) {
    g_printerr ("Missing launch line.\n");
    return -1;
  }

  loop = g_main_loop_new (NULL, FALSE);

  /* create a server instance */
  server = gst_rtsp_server_new ();
  g_object_set (server, "service", port, NULL);

  /* setup TLS if enabled */
  if (enable_tls) {
    if (cert_file) {
      /* load certificate from file */
      cert = g_tls_certificate_new_from_file (cert_file, &error);
      if (cert == NULL) {
        g_printerr ("failed to load certificate from %s: %s\n", cert_file, error->message);
        g_clear_error (&error);
        return -1;
      }
    } else {
      /* use embedded test certificate */
      cert = g_tls_certificate_new_from_pem ("-----BEGIN CERTIFICATE-----"
          "MIIDJTCCAg2gAwIBAgIUVTEqSTAQM0HYeKJqqML8rxS9CSEwDQYJKoZIhvcNAQEL"
          "BQAwFDESMBAGA1UEAwwJbG9jYWxob3N0MB4XDTI1MTEyNjA4MDIxMloXDTM1MTEy"
          "NDA4MDIxMlowFDESMBAGA1UEAwwJbG9jYWxob3N0MIIBIjANBgkqhkiG9w0BAQEF"
          "AAOCAQ8AMIIBCgKCAQEAtXHSk00KldEdqMiaMvQd+7htqcWWP3t/LTmw0SYq/g76"
          "xB5817XRDvEFH8IHuUs3vFzaXpGM3n8sgv7j72B4JAI3vvEBwxRhuJfEJuYO4l1p"
          "l9VHeh01N8vhT+gTZD/SLJ+ZKi/6F7w+Tn6yynuS9ZBtwzd/2tWJXJZIBPQpPLLe"
          "x72uIBoRtlmSOadKAKpYnLSbXej+Iswt49yJ7peyfnrTt3rSM8hDStX8RKNdDp3S"
          "A1z7Hs6T2nOU9UkLO2lD3IcU67PxZBY2LPZLD62ur9hgj5oM54U4JKm2vacablDq"
          "OxGW9Rxgtj/c3MfEyGevD1Dkf7rprefAdFAFRk6SrwIDAQABo28wbTAdBgNVHQ4E"
          "FgQUK6NCOjItSdmmFJoXLzGIfI8AgVYwHwYDVR0jBBgwFoAUK6NCOjItSdmmFJoX"
          "LzGIfI8AgVYwDwYDVR0TAQH/BAUwAwEB/zAaBgNVHREEEzARgglsb2NhbGhvc3SH"
          "BH8AAAEwDQYJKoZIhvcNAQELBQADggEBAAilaym98CIYN6orzH4ypWzwbQQtR8dC"
          "Wro/o+W0syXgkjfGpLhVVOvJ2ZN9Ejy0vzQbOzgqpjQNLzg7t4vf6XzsZ1k+husO"
          "t24hVtT+Sxk/kBq+HUJFzdlwmGoH4pfrRx8fIpbaWeuSBkf0K4/JInh/cVqFyTU0"
          "0z5gxqIdRipyWlN2vE+tOu9deWnSEcUtqbZE3ayr1CJv4aTnz5iUuvN+l+IoN44/"
          "5BPIj+aWOprcrGFvBQsdbiwJ1+AWQngUlR1kXTHzj2rmswoRVmWb66p7nrd4auIz"
          "Tzeu/dkIIRgIDleEaAwFQMmYaXlRRTZ3/SY8B8eHwJWRDHGnXypkap4="
          "-----END CERTIFICATE-----"
          "-----BEGIN PRIVATE KEY-----"
          "MIIEvQIBADANBgkqhkiG9w0BAQEFAASCBKcwggSjAgEAAoIBAQC1cdKTTQqV0R2o"
          "yJoy9B37uG2pxZY/e38tObDRJir+DvrEHnzXtdEO8QUfwge5Sze8XNpekYzefyyC"
          "/uPvYHgkAje+8QHDFGG4l8Qm5g7iXWmX1Ud6HTU3y+FP6BNkP9Isn5kqL/oXvD5O"
          "frLKe5L1kG3DN3/a1YlclkgE9Ck8st7Hva4gGhG2WZI5p0oAqlictJtd6P4izC3j"
          "3Inul7J+etO3etIzyENK1fxEo10OndIDXPsezpPac5T1SQs7aUPchxTrs/FkFjYs"
          "9ksPra6v2GCPmgznhTgkqba9pxpuUOo7EZb1HGC2P9zcx8TIZ68PUOR/uumt58B0"
          "UAVGTpKvAgMBAAECggEAL7a420d9KxyMoh/ufMu5PsKnA+gTtKnzLZ9oIffZgmnK"
          "A9zIk6kaSsWSxWEuysk+5Oe9/PRliPUEbYY9xmsl7MIwiqOyBOzNLc+rI1eIPnq2"
          "E9lgLHqVzhBtNagfwVMPH/DwRCnNqIQ2Fko3Fgwc/zp1wspLcu6IarKSScszNOSb"
          "WLVppxOle+1d8lCh2Nd6va9peDjC5C5GjQf9GgJUfwuztW0GHKHGoNsYKU951KHq"
          "5UVpuAO1B1PMWKTfB4yAixRJsX48w7rRTBGUcM3WDOPl3kGSfJri0OsOsO1paWbB"
          "Vy1JwiWfoqnY8qDuxxigNmUzRXwsr5wGjNjURyG7sQKBgQDU1yMJXpT5HMgXzuSK"
          "Y5PdETaKi4zzv7Mnqfw4sbRArUHG8tCDa0f+KZ5wN7wI29R+MHgQOFy9+hYaQpJ8"
          "okkknxqKmTe/q4ckuDvunB20HrRvTzE1+tjViXofsc/wFMLp7VYGhJmtbtWfZwu6"
          "k+rG1IsOuNewuF8z6N1AvSkk2wKBgQDaPOKA64I8WIXz/WT0pshqDxHwRDMsr8nP"
          "XUfwegH6R1d9d2HLrwrXrGgL2e3J1+Gqd2qfLmDEZHAU8G4DYHpYlX97pjwrCXY/"
          "BBbWOMPHMJZ86PSUDCyHCDBl4OjtG6tA1Pyzl+I/LExysNtNYEH5ruIXzyejndo3"
          "RIr2r0MnvQKBgFCN7DDLn055WjHImC7YaUouDZp6HqrSTxgf+dnrR/GCoXaOx+Q1"
          "YlYLom+OaJhhuxbXeVmKO2+bi2n88DxDn7NAlGcIflUIsmlvYR957rQROvE148Yu"
          "XorTMWl1fuG6udqXfQuSfCdr32YpNgMzoJQINWkpBFlaLo4TAEpUTZIpAoGAdepD"
          "r8iP268w4T3eWFntG3D9DkarJ8/rSIFsJ0Ck5Oe7G+1vB7CSOSnMJesgEdj08zgG"
          "ge97FWH3NTkbF/P+5vIPqW2OQOqh2zaIaELPdUaJaQAtdfiF7oe8Lq+w6rvycdsi"
          "lp7P/bYfsDBirZH+07tsKdUh48OcbhQ4yUS1EjkCgYEAvtJJLJhe2Rq3IvbmZikP"
          "loaDfFr7cY7pEEcs5wn6j2VkbAPFLwy+E+PTTPSNR1AQlKt5azxMon4CyuYzKKS7"
          "qrvZ9spCjtEF64anmSKZqajKDts+vKABoVRjuH1fdbMGSSToIwbQZsonlAr+sMv7"
          "PHThPB0I79CMoCJOTeYSLMQ="
          "-----END PRIVATE KEY-----", -1, &error);
      if (cert == NULL) {
        g_printerr ("failed to parse PEM: %s\n", error->message);
        g_clear_error (&error);
        return -1;
      }
    }

    auth = gst_rtsp_auth_new ();
    gst_rtsp_auth_set_tls_certificate (auth, cert);
    gst_rtsp_auth_set_tls_authentication_mode (auth, G_TLS_AUTHENTICATION_NONE);
    g_object_unref (cert);

    /* Create a token for anonymous access with media factory role */
    token = gst_rtsp_token_new (GST_RTSP_TOKEN_MEDIA_FACTORY_ROLE, G_TYPE_STRING,
        "anonymous", NULL);
    gst_rtsp_auth_set_default_token (auth, token);
    gst_rtsp_token_unref (token);

    gst_rtsp_server_set_auth (server, auth);
    g_object_unref (auth);
  }

  /* get the mount points for this server, every server has a default object
   * that be used to map uri mount points to media factories */
  mounts = gst_rtsp_server_get_mount_points (server);

  /* make a media factory for a test stream. The default media factory can use
   * gst-launch syntax to create pipelines.
   * any launch line works as long as it contains elements named pay%d. Each
   * element with pay%d names will be a stream */
  factory = gst_rtsp_media_factory_new ();
  gst_rtsp_media_factory_set_launch (factory, argv[1]);
  gst_rtsp_media_factory_set_shared (factory, TRUE);
  gst_rtsp_media_factory_set_enable_rtcp (factory, !disable_rtcp);

  /* Set permissions for anonymous access when TLS is enabled */
  if (enable_tls) {
    GstRTSPPermissions *permissions;
    permissions = gst_rtsp_permissions_new ();
    gst_rtsp_permissions_add_role (permissions, "anonymous",
        GST_RTSP_PERM_MEDIA_FACTORY_ACCESS, G_TYPE_BOOLEAN, TRUE,
        GST_RTSP_PERM_MEDIA_FACTORY_CONSTRUCT, G_TYPE_BOOLEAN, TRUE, NULL);
    gst_rtsp_media_factory_set_permissions (factory, permissions);
    gst_rtsp_permissions_unref (permissions);
  }

  /* attach the test factory to the /test url */
  gst_rtsp_mount_points_add_factory (mounts, "/test", factory);

  /* don't need the ref to the mapper anymore */
  g_object_unref (mounts);

  /* attach the server to the default maincontext */
  if (gst_rtsp_server_attach (server, NULL) == 0) {
    g_printerr ("failed to attach the server\n");
    return -1;
  }

  /* start serving */
  if (enable_tls)
    g_print ("stream ready at rtsps://127.0.0.1:%s/test\n", port);
  else
    g_print ("stream ready at rtsp://127.0.0.1:%s/test\n", port);
  g_main_loop_run (loop);

  return 0;
}
