#ifndef __PICOBJDEPOSITORYTS_H__
#define __PICOBJDEPOSITORYTS_H__
#include <map>
#include <string>
#include "tchar.h"
#include "PicObjBase.h"
//
#define TSPICOBJID_INVALID (0)
#define TSPICOBJID_BEGIN (1)
//
class CPicObjDepositoryTS {
public:
	//
	struct PicObjDataTS
	{
		PicObjDataTS( PicObjBase* pPicObj );
		~PicObjDataTS();

		BOOL GetOccupy();
		void ReleaseOccupy();

		unsigned int m_uRefCount;
		PicObjBase* m_pPicObj;
		HANDLE m_hEventCanOccupy;
		HANDLE m_hEventCancelAccess;
	};
	//
	typedef std::basic_string< TCHAR > string_type;
	typedef unsigned int picobj_id_type;
	typedef std::map< picobj_id_type, PicObjDataTS* > picid2data_map_type;

public:
	CPicObjDepositoryTS();
	~CPicObjDepositoryTS();

public:
	static CPicObjDepositoryTS* GetInstance();
	BOOL CreatePicObj( const string_type& strFilePath, picobj_id_type& idPicObj );
	void DestroyPicObj( picobj_id_type idPicObj );
	BOOL GetPicObj( picobj_id_type idPicObj, PicObjBase** ppPicObj );
	void ReleasePicObj( picobj_id_type idPicObj );
	// clear all picture objects immediately. call it after editors stop using pictures and BEFORE GdiplusShutdown.
	void Shutdown();

private:
	void _ClearAllPicObj();
	unsigned int _allocateId();
	BOOL _HasPicObj( picobj_id_type idPicObj ) const;
	BOOL _HasPicObj( const string_type& strFilePath, picobj_id_type* pPicObjId ) const;
	PicObjDataTS* _GetPicObjData( picobj_id_type idPicObj );
	BOOL _SafeEnterFunc();
	void _SafeExitFunc();

private:
	picid2data_map_type m_mapId2PicData;
	HANDLE m_hEventAccessSafe;
	HANDLE m_hEventCancelAccess;
};

#define TSPICOBJDEPOSITORY_INSTANCE (CPicObjDepositoryTS::GetInstance())



#endif //__PICOBJDEPOSITORYTS_H__