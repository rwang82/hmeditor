#ifndef __HMPHYCARET_H__
#define __HMPHYCARET_H__

class HMPhyCaret {
public:
	enum ENUMPHYCARETSTATE { EPHYCARET_STATE_WRITE = 0, EPHYCARET_STATE_BLACK };
	struct PosDescribe {
		int m_nXPos;
		int m_nYPos;
		int m_nWidth;
		int m_nHeight;
	};
public:
	HMPhyCaret();
	~HMPhyCaret();
	
public:
	void AttachToWnd( HWND hWndDest );
	void MoveTo( int x, int y, int nWidth, int nHeight );
	void SetVisible( BOOL bShow );
	void SetFocusState( BOOL bOwnFocus );
	BOOL IsVisible();
	void DrawCaretToOrigin() { return _DrawCaretToOrigin(); }
	void Blink1Frame() { return _Blink1Frame(); }
	BOOL GetCurPos( PosDescribe* pPosDescribe );
	ENUMPHYCARETSTATE GetCurState() { return m_eState; }

private:
	static DWORD WINAPI DrawCaretThreadProc( LPVOID lpParameter );
	
private:
	void _ClearAll();
	void _StartDrawCaretThread();
	BOOL _IsStartDrawCaret() { return ( m_hDrawCaretThread != NULL ); }	
	BOOL _DoInvertCaret( PosDescribe* pPosDescribe );
	void _DrawCaretToOrigin();
	void _Blink1Frame();
	BOOL _SafeEnterFunc();
	void _SafeExitFunc();
	void _SetFocusState( BOOL bOwnFocus );
	
private:
	HWND m_hWndAttached;
	ENUMPHYCARETSTATE m_eState;
	PosDescribe m_PosCur;
	HANDLE m_hEventAccessSafe;
	HANDLE m_hEventCancelAccess;
	HANDLE m_hDrawCaretThread;
	unsigned int m_uFlag;
	unsigned int m_uBlinkTime;
};


#endif //__HMPHYCARET_H__