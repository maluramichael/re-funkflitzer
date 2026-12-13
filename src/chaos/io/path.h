#ifndef PATH_H
#define PATH_H

// names of files and directories, names invented; the results are in buffers of their own

// p_path as seen from the directory p_base, 0 = from the current one
const char* __fastcall MakeRelativePath(const char* p_base, const char* p_path); // 0x43fe20
// sets the current directory to p_path, or to the directory of that file; 0 = failed
int __fastcall ChangeDirectory(const char* p_path); // 0x4407b0
// p_path without the file name
const char* __fastcall GetDirectoryOfPath(const char* p_path); // 0x440820
// the current directory of a drive, 0 = the current one, 'A' and 'a' work as well as 1
int __fastcall GetDirectory(int p_drive, char* p_path); // 0x440850
// p_name as seen from p_directory (0 = the current one), as a full path
char* __fastcall GetFullPath(const char* p_directory, const char* p_name); // 0x4408c0

#endif
