#ifndef __CMDDELETETXTDATAINTXTSEG_H__
#define __CMDDELETETXTDATAINTXTSEG_H__
#include "HMEditorCmdBase.h"
#include <string>
#include "tchar.h"
//
class HMEditorRoot;
//
class CCmdDeleteTxtDataInTxtSeg : public HMEditorCmdBase {
public:
	typedef std::basic_string< TCHAR > string_type;
	enum ENUMOPERATIONTYPE { EOPTYPE_BACK = 0, EOPTYPE_DELETE };
public:
	CCmdDeleteTxtDataInTxtSeg( HMEditorRoot* pEditorRoot, unsigned int uStuffObjId, unsigned int uPoxCharIndex, unsigned int uDelCharCount, ENUMOPERATIONTYPE eOpType );
	virtual ~CCmdDeleteTxtDataInTxtSeg();
	
	// interface of HMEditorCmdBase
public:
	virtual BOOL Execute();
	virtual BOOL Rollback();

private:
	HMEditorRoot* m_pEditorRoot;
	unsigned int m_uStuffObjId;
	unsigned int m_uPosCharIndex;
	string_type m_strTxtData;
	unsigned int m_uDelCharCount;
	BOOL m_bExecute;
	ENUMOPERATIONTYPE m_eOpType;
};



#endif //__CMDDELETETXTDATAINTXTSEG_H__