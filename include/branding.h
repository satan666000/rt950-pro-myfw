/* branding.h - Firmware identity. Edit these to rename your build. */
#ifndef BRANDING_H
#define BRANDING_H

#define FW_NAME     "MYFW"
#define FW_TAGLINE  "RT-950 Pro custom firmware"
#define FW_VERSION  "v0.1.0"

#define FW_NAME_LEN ((int)(sizeof(FW_NAME) - 1))
#define FW_TAG_LEN  ((int)(sizeof(FW_TAGLINE) - 1))
#define FW_VER_LEN  ((int)(sizeof(FW_VERSION) - 1))

#endif /* BRANDING_H */
