SUMMARY = "RTSP Server Launch Application"
DESCRIPTION = "A test application for GStreamer RTSP Server that creates RTSP streams from gst-launch pipelines"
LICENSE = "LGPL-2.0-or-later"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/LGPL-2.0-or-later;md5=6d2d9952d88b50a51a5c73dc431d06c7"

DEPENDS = "gstreamer1.0 glib-2.0 gstreamer1.0-rtsp-server"

SRC_URI = "file://test-launch.c"

S = "${WORKDIR}"

inherit pkgconfig

do_compile() {
    ${CC} test-launch.c \
        `pkg-config --cflags gstreamer-1.0 gstreamer-rtsp-server-1.0 gio-2.0 gobject-2.0` \
        `pkg-config --libs gstreamer-rtsp-server-1.0 gstreamer-1.0 gio-2.0 gobject-2.0` \
        ${CFLAGS} ${LDFLAGS} \
        -o rtsp-launch
}

do_install() {
    install -d ${D}${bindir}
    install -m 0755 rtsp-launch ${D}${bindir}/
}

FILES:${PN} = "${bindir}/rtsp-launch"

RDEPENDS:${PN} = "gstreamer1.0 gstreamer1.0-rtsp-server gstreamer1.0-plugins-base gstreamer1.0-plugins-good"
