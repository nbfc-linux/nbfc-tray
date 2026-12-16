#ifndef NBFC_TRAY_LOG_H_
#define NBFC_TRAY_LOG_H_

#include <stdio.h>

#define WARN(...) g_warning("nbfc-tray: " __VA_ARGS__)
#define INFO(...) g_info("nbfc-tray: " __VA_ARGS__)

#endif
