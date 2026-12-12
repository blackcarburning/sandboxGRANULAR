#pragma once
#include <new>
#include <cwchar>
#include <cstring>
#include <ole2.h>
#include <shlobj.h>

namespace mygrain::cef {
inline HRESULT loopFileDataObject(const wchar_t* path,IDataObject** data){
 PIDLIST_ABSOLUTE item=nullptr;
 const auto parsed=SHParseDisplayName(path,nullptr,&item,0,nullptr);
 if(FAILED(parsed))return parsed;
 PCUITEMID_CHILD children[]{ILFindLastID(item)};
 auto parent=ILCloneFull(item);
 HRESULT result=E_OUTOFMEMORY;
 if(parent){
  if(ILRemoveLastID(parent))result=SHCreateDataObject(parent,1,children,nullptr,__uuidof(IDataObject),reinterpret_cast<void**>(data));
  else result=E_INVALIDARG;
  CoTaskMemFree(parent);
 }
 CoTaskMemFree(item);
 if(FAILED(result))return result;
 FORMATETC format{CF_HDROP,nullptr,DVASPECT_CONTENT,-1,TYMED_HGLOBAL};
 if((*data)->QueryGetData(&format)==S_OK)return S_OK;
 const auto bytes=(std::wcslen(path)+1)*sizeof(wchar_t);
 const auto memory=GlobalAlloc(GMEM_MOVEABLE|GMEM_ZEROINIT,sizeof(DROPFILES)+bytes+sizeof(wchar_t));
 auto* drop=memory?static_cast<DROPFILES*>(GlobalLock(memory)):nullptr;
 if(drop){
  drop->pFiles=sizeof(DROPFILES);drop->fWide=TRUE;std::memcpy(drop+1,path,bytes);GlobalUnlock(memory);
  STGMEDIUM payload{};payload.tymed=TYMED_HGLOBAL;payload.hGlobal=memory;
  result=(*data)->SetData(&format,&payload,TRUE);
  if(SUCCEEDED(result))return result;
 }else result=E_OUTOFMEMORY;
 if(memory)GlobalFree(memory);
 (*data)->Release();*data=nullptr;
 return result;
}

class LoopFileDropSource final:public IDropSource {
 ULONG refs=1;
public:
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid,void** object) override {
  if(!object)return E_POINTER;
  *object=nullptr;
  if(iid!=__uuidof(IUnknown)&&iid!=__uuidof(IDropSource))return E_NOINTERFACE;
  *object=static_cast<IDropSource*>(this);AddRef();return S_OK;
 }
 ULONG STDMETHODCALLTYPE AddRef() override {return ++refs;}
 ULONG STDMETHODCALLTYPE Release() override {const auto remaining=--refs;if(!remaining)delete this;return remaining;}
 HRESULT STDMETHODCALLTYPE QueryContinueDrag(BOOL escape,DWORD keys) override {
  return escape?DRAGDROP_S_CANCEL:(keys&MK_LBUTTON)?S_OK:DRAGDROP_S_DROP;
 }
 HRESULT STDMETHODCALLTYPE GiveFeedback(DWORD) override {return DRAGDROP_S_USEDEFAULTCURSORS;}
};

inline void dragLoopFile(const wchar_t* path){
 if(FAILED(OleInitialize(nullptr)))return;
 IDataObject* data=nullptr;
 if(SUCCEEDED(loopFileDataObject(path,&data))){
  auto* source=new(std::nothrow) LoopFileDropSource;
  if(source){DWORD effect=0;DoDragDrop(data,source,DROPEFFECT_COPY,&effect);source->Release();}
  data->Release();
 }
 OleUninitialize();
}
}
