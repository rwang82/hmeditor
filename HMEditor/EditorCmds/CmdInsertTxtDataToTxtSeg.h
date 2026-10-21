#ifndef __CMDINSERTTXTDATATOTXTSEG_H__
#define __CMDINSERTTXTDATATOTXTSEG_H__
#include "HMEditorCmdBase.h"
#include <string>
#include "tchar.h"
//
class HMEditorRoot;
//
class CCmdInsertTxtDataToTxtSeg : public HMEditorCmdBase {
public:
	typedef std::basic_string< TCHAR > string_type;
public:
	CCmdInsertTxtDataToTxtSeg( HMEditorRoot* pEditorRoot, unsigned int uStuffObjId, unsigned int uPoxCharIndex, const string_type& strData );
	virtual ~CCmdInsertTxtDataToTxtSeg();

	// interface of HMEditorCmdBase
public:
	virtual BOOL Execute();
	virtual BOOL Rollback();

private:
	HMEditorRoot* m_pEditorRoot;
	unsigned int m_uStuffObjId;
	unsigned int m_uPosCharIndex;
	string_type m_strData;
	BOOL m_bExecute;
};



#endif //__CMDINSERTTXTDATATOTXTSEG_H__