#include "stdafx.h"
#include "TxtBreaker.h"

namespace {
	inline BOOL IsHighSurrogate( TCHAR ch ) {
		return ( ch >= 0xD800 ) && ( ch <= 0xDBFF );
	}
	inline BOOL IsLowSurrogate( TCHAR ch ) {
		return ( ch >= 0xDC00 ) && ( ch <= 0xDFFF );
	}
}

// The half-width and the ideographic space are the break opportunities of
// the SPACE kind; the zero-width space joins them - a break point that
// costs no width, so a long URL with preplanted U+200Bs wraps at them
// instead of at any character. The no-break space stays inside the WORD
// run around it.
BOOL TxtBreaker::_IsSpaceChar( unsigned int uCodePoint ) {
	return ( uCodePoint == 0x0020 ) || ( uCodePoint == 0x3000 ) || ( uCodePoint == 0x200B );
}

// Han (unified, extension A, compatibility) breaks between its
// characters; kana joins that per-character breaking, the usual CJK IM
// behavior. CJK punctuation and kinsoku are a later refinement.
BOOL TxtBreaker::_IsCjkChar( unsigned int uCodePoint ) {
	return ( ( uCodePoint >= 0x4E00 ) && ( uCodePoint <= 0x9FFF ) )
		|| ( ( uCodePoint >= 0x3400 ) && ( uCodePoint <= 0x4DBF ) )
		|| ( ( uCodePoint >= 0xF900 ) && ( uCodePoint <= 0xFAFF ) )
		|| ( ( uCodePoint >= 0x3040 ) && ( uCodePoint <= 0x30FF ) );
}

ENUMTXTSEGKIND TxtBreaker::GetCharKind( const TCHAR* szTxtData, unsigned int uCharCount, unsigned int uCharIndex, unsigned int& uCharUnitCount ) {
	TCHAR ch = szTxtData[ uCharIndex ];

	uCharUnitCount = 1;
	if ( IsHighSurrogate( ch ) ) {
		// a surrogate pair is one unit (an emoji and the like) and never
		// splits: it is WORD material whatever it encodes
		if ( ( uCharIndex + 1 < uCharCount ) && IsLowSurrogate( szTxtData[ uCharIndex + 1 ] ) )
			uCharUnitCount = 2;
		return TXTSEGKIND_WORD;
	}
	if ( IsLowSurrogate( ch ) )
		return TXTSEGKIND_WORD;   // a stray low surrogate keeps with the run
	unsigned int uCodePoint = ( unsigned int )ch;
	if ( _IsSpaceChar( uCodePoint ) )
		return TXTSEGKIND_SPACE;
	if ( _IsCjkChar( uCodePoint ) )
		return TXTSEGKIND_CJK;
	return TXTSEGKIND_WORD;
}

void TxtBreaker::Break( const TCHAR* szTxtData, unsigned int uCharCount, seg_container_type& containerSeg ) {
	unsigned int uIndex = 0;
	unsigned int uBegin;
	unsigned int uUnitCount;
	unsigned int uNextUnitCount;
	ENUMTXTSEGKIND eKind;
	ENUMTXTSEGKIND eKindNext;
	TxtBreakSeg seg;

	containerSeg.clear();
	if ( !szTxtData || ( uCharCount == 0 ) )
		return;

	while ( uIndex < uCharCount ) {
		uUnitCount = 1;
		eKind = GetCharKind( szTxtData, uCharCount, uIndex, uUnitCount );
		uBegin = uIndex;
		uIndex += uUnitCount;
		if ( eKind != TXTSEGKIND_CJK ) {
			// a SPACE run merges with the spaces after it, a WORD run with
			// the non-CJK material after it; a kind change splits the run
			while ( uIndex < uCharCount ) {
				uNextUnitCount = 1;
				eKindNext = GetCharKind( szTxtData, uCharCount, uIndex, uNextUnitCount );
				if ( eKindNext != eKind )
					break;
				uIndex += uNextUnitCount;
			}
		}
		seg.m_uCharBegin = uBegin;
		seg.m_uCharEnd = uIndex;
		seg.m_eKind = eKind;
		containerSeg.push_back( seg );
	}
}
