#include "windows_file_drag.h"
#include <shellapi.h>
#include <cwchar>
#include <cstdio>

int main(){
 const auto init=OleInitialize(nullptr);std::printf("OleInitialize=0x%08lx\n",static_cast<unsigned long>(init));
 if(FAILED(init))return 1;
 wchar_t folder[MAX_PATH]{},path[MAX_PATH]{};
 std::puts("Checking temporary file");std::fflush(stdout);
 if(!GetTempPathW(MAX_PATH,folder)||!GetTempFileNameW(folder,L"mgd",0,path)){std::printf("Temp error %lu\n",GetLastError());return 2;}
 wchar_t canonical[MAX_PATH]{};
 if(!GetLongPathNameW(path,canonical,MAX_PATH))return 2;
 std::printf("Temp path canonicalized=%d\n",std::wcscmp(path,canonical)!=0);std::wcscpy(path,canonical);
 std::puts("Creating Shell data object");std::fflush(stdout);
 IDataObject* data=nullptr;
 const auto result=mygrain::cef::loopFileDataObject(path,&data);
 std::printf("DataObject=0x%08lx\n",static_cast<unsigned long>(result));std::fflush(stdout);
 if(FAILED(result)){std::printf("Cannot create file data object: 0x%lx\n",static_cast<unsigned long>(result));return 3;}
 FORMATETC format{CF_HDROP,nullptr,DVASPECT_CONTENT,-1,TYMED_HGLOBAL};
 STGMEDIUM payload{};
 const auto read=data->GetData(&format,&payload);
 std::printf("GetData=0x%08lx\n",static_cast<unsigned long>(read));std::fflush(stdout);
 if(FAILED(read)){std::printf("CF_HDROP unavailable: 0x%lx\n",static_cast<unsigned long>(read));return 4;}
 wchar_t exported[MAX_PATH]{};
 const auto files=static_cast<HDROP>(payload.hGlobal);
 const auto count=DragQueryFileW(files,0xffffffff,nullptr,0),length=DragQueryFileW(files,0,exported,MAX_PATH);
 const bool matched=count==1&&length&&std::wcscmp(path,exported)==0;
 std::printf("CF_HDROP count=%u length=%u exactPath=%d\n",count,length,matched);std::fflush(stdout);
 ReleaseStgMedium(&payload);data->Release();DeleteFileW(path);OleUninitialize();
 if(!matched)return 5;
 std::puts("Shell CF_HDROP contains exactly the original local file path");
}
