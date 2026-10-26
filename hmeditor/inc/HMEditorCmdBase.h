#ifndef __HMEDITORCMDBASE_H__
#define __HMEDITORCMDBASE_H__

class HMEditorCmdBase {
public:
	HMEditorCmdBase(){};
	virtual ~HMEditorCmdBase(){}

	// interface 
public:
	virtual BOOL Execute() = 0;
	virtual BOOL Rollback() = 0;

};

#endif //__HMEDITORCMDBASE_H__