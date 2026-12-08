#ifndef LOADER_H
#define LOADER_H

#include <base.h>
#include <string_view>

/** Small Win32 message-box helper used by the plugin. */
int MessageBox( std::string_view text, std::string_view title = PROJECT_NAME, UINT type = MB_OK );

#endif // LOADER_H
