#include "windows_file_drag.h"
#include <shellapi.h>
#include <cwchar>
#include <cstdio>

int main(){
 const auto init=OleInitialize(nullptr);std::printf("OleInitialize=0x%08lx\n",static_cast<unsigned long>(init));
 if(FAILED(init))return 1;
 wchar_t folder[MAX_PATH]{},path[MAX_PATH]{};
 if(!GetTempPathW(MAX_PATH,folder)||!GetTempFileNameW(folder,L"mgd",0,path))return 2;
 IDataObject* data=nullptr;
 const auto result=mygrain::cef::loopFileDataObject(path,&data);
 if(FAILED(result)){std::printf("Cannot create file data object: 0x%lx\n",static_cast<unsigned long>(result));return 3;}
 FORMATETC format{CF_HDROP,nullptr,DVASPECT_CONTENT,-1,TYMED_HGLOBAL};
 STGMEDIUM payload{};
 const auto read=data->GetData(&format,&payload);
 if(FAILED(read)){std::printf("CF_HDROP unavailable: 0x%lx\n",static_cast<unsigned long>(read));return 4;}
 wchar_t exported[MAX_PATH]{};
 const auto files=static_cast<HDROP>(payload.hGlobal);
 const bool matched=DragQueryFileW(files,0xffffffff,nullptr,0)==1&&DragQueryFileW(files,0,exported,MAX_PATH)&&std::wcscmp(path,exported)==0;
 ReleaseStgMedium(&payload);data->Release();DeleteFileW(path);OleUninitialize();
 if(!matched)return 5;
 std::puts("Shell CF_HDROP contains exactly the original local file path");
}
