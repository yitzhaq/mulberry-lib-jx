/******************************************************************************
 JXSubstituteFonts.h

	Interface for the JXSubstituteFonts class.

	Copyright (c) 2026 Mulberry contributors. All rights reserved.

 ******************************************************************************/

#ifndef _H_JXSubstituteFonts
#define _H_JXSubstituteFonts

#if !defined _J_UNIX && !defined ACE_LACKS_PRAGMA_ONCE
#pragma once
#endif

#include <JFontStyle.h>
#include <JString16.h>
#include <X11/Xlib.h>
#include <X11/Xft/Xft.h>

typedef struct hb_buffer_t	hb_buffer_t;
typedef struct hb_font_t	hb_font_t;

class JXSubstituteFonts
{
public:

	enum EmojiStyle
	{
		kColorEmoji,
		kBlackWhiteEmoji,
		kTextEmoji,
		kPrintText		// only characters of iso-8859-1
	};

	// Returns kJTrue if the character should be drawn as the text.

	typedef JBoolean	(*TextFn)(const JCharacter16* str, const JSize charCount,
								  JString* text);

public:

	JXSubstituteFonts(Display* display, XftFont* font, const JCharacter* name,
					  const JSize size, const JFontStyle& style);

	~JXSubstituteFonts();

	JSize	DrawString16(XftDraw* draw, const XftColor* color,
						 const JCoordinate x, const JCoordinate y,
						 const JCharacter16* str, const JSize charCount,
						 const EmojiStyle emojiStyle, const TextFn textFn);

	static JBoolean	IsRequired16(const JCharacter16* str, const JSize charCount);
	static JString	GetPrintText(const JCharacter16* str, const JSize charCount,
								 const TextFn textFn);
	static XftFont*	OpenColorFont(Display* display, const JSize size);

private:

	struct FoundFont
	{
		FcChar32	c;
		XftFont*	font;	// can be NULL
	};

private:

	Display*	itsDisplay;			// we don't own this
	XftFont*	itsFont;			// we don't own this, JXFontManager does

	XftPattern*	itsPattern;			// what was asked for
	FcFontSet*	itsFontSet;			// installed fonts, best match first; can be NULL
	XftFont**	itsSubstitutes;		// one for each in itsFontSet; NULL => not used yet
	FoundFont*	itsFoundFonts;		// recent results of GetSubstitute()

	XftFont*		itsColorFont;	// can be NULL
	hb_font_t*		itsColorShaper;	// can be NULL
	hb_buffer_t*	itsShapeBuffer;	// can be NULL

private:

	XftFont*	GetFont(const JCharacter16* str, JSize* charCount,
						const EmojiStyle emojiStyle, const TextFn textFn,
						JString* text);
	XftFont*	GetSubstitute(const FcChar32 c);
	XftFont*	FindSubstitute(const FcChar32 c);
	JSize		DrawColorCharacter(XftDraw* draw, const XftColor* color,
								   const JCoordinate x, const JCoordinate y,
								   const JCharacter16* str, const JSize charCount);

	// not allowed

	JXSubstituteFonts(const JXSubstituteFonts& source);
	const JXSubstituteFonts& operator=(const JXSubstituteFonts& source);
};

#endif
