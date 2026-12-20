#ifndef __TXTBREAKER_H__
#define __TXTBREAKER_H__
#include <deque>
#include "tchar.h"
//
// Text segmentation for line breaking - a small Win32 subset of the
// break-opportunity model. A SPACE run merges into one segment (the
// half-width and ideographic spaces, and the zero-width space U+200B as a
// break point of no width), each CJK character is a segment of its own
// (breakable on both sides), each CJK / full-width punctuation is a segment
// of its own carrying its kinsoku flags (must not start a line / must not
// end a line; the layout consumer honours them by pushing the preceding
// character down or by taking the following content along), and every other
// run (latin words, digits, ASCII punctuation, surrogate pairs) is one
// atomic segment a line never breaks inside, except through the emergency
// character fallback of the layout consumer.
//
enum ENUMTXTSEGKIND {
	TXTSEGKIND_SPACE = 0,
	TXTSEGKIND_CJK,
	TXTSEGKIND_WORD,
	TXTSEGKIND_PUNCT,
};
//
struct TxtBreakSeg {
	unsigned int m_uCharBegin;   // index of the first TCHAR of the segment
	unsigned int m_uCharEnd;     // one past the last TCHAR of the segment
	ENUMTXTSEGKIND m_eKind;
	BOOL m_bNoLineStart;         // kinsoku: a closing punctuation, must not open a line
	BOOL m_bNoLineEnd;           // kinsoku: an opening punctuation, must not end a line
};
//
class TxtBreaker {
public:
	typedef std::deque< TxtBreakSeg > seg_container_type;

public:
	// Split szTxtData[0, uCharCount) into segments. An empty or NULL text
	// yields no segments. A segment never starts or ends between the two
	// halves of a surrogate pair.
	static void Break( const TCHAR* szTxtData, unsigned int uCharCount, seg_container_type& containerSeg );

	// The kind of the code point at uCharIndex; uCharUnitCount receives
	// how many TCHAR units it occupies (2 for a surrogate pair).
	static ENUMTXTSEGKIND GetCharKind( const TCHAR* szTxtData, unsigned int uCharCount, unsigned int uCharIndex, unsigned int& uCharUnitCount );

private:
	static BOOL _IsSpaceChar( unsigned int uCodePoint );
	static BOOL _IsCjkChar( unsigned int uCodePoint );
	static BOOL _IsPunctNoLineStart( unsigned int uCodePoint );
	static BOOL _IsPunctNoLineEnd( unsigned int uCodePoint );
};

#endif //__TXTBREAKER_H__
