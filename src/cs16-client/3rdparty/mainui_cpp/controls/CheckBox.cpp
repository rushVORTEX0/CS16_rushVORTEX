/*
CheckBox.h - checkbox
Copyright (C) 2010 Uncle Mike
Copyright (C) 2017 a1batross

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#include "extdll_menu.h"
#include "BaseMenu.h"
#include "CheckBox.h"
#include "Utils.h"

CMenuCheckBox::CMenuCheckBox() : BaseClass()
{
	SetCharSize( QM_DEFAULTFONT );
	SetSize( 32, 32 );
	SetPicture( UI_CHECKBOX_EMPTY,
		UI_CHECKBOX_FOCUS,
		UI_CHECKBOX_PRESSED,
		UI_CHECKBOX_ENABLED,
		UI_CHECKBOX_GRAYED );
	bChecked = false;
	eFocusAnimation = QM_HIGHLIGHTIFFOCUS;
	iFlags |= QMF_DROPSHADOW;
	bChangeOnPressed = false;
	colorBase = uiColorWhite;
	colorFocus = uiColorWhite;
	iMask = 0;
	bInvertMask = false;
}

/*
=================
CMenuCheckBox::Init
=================
*/
void CMenuCheckBox::VidInit( void )
{
	colorText.SetDefault( uiColorHelp );
	BaseClass::VidInit();
	m_scTextPos.x = m_scPos.x + ( m_scSize.w * 1.25f );
	m_scTextPos.y = m_scPos.y;

	m_scTextSize.w = g_FontMgr->GetTextWideScaled( font, szName, m_scChSize );
	m_scTextSize.h = m_scChSize;
}

bool CMenuCheckBox::KeyUp( int key )
{
	if( iFlags & QMF_GRAYED )
		return false;

	const char	*sound = 0;

	if( UI::Key::IsLeftMouse( key ) && FBitSet( iFlags, QMF_HASMOUSEFOCUS ))
		sound = uiStatic.sounds[SND_GLOW];
	else if( UI::Key::IsEnter( key ) && !FBitSet( iFlags, QMF_MOUSEONLY ))
		sound = uiStatic.sounds[SND_GLOW];

	if( sound )
	{
		_Event( QM_RELEASED );
		if( !bChangeOnPressed )
		{
			bChecked = !bChecked;	// apply on release
			SetCvarValue( bChecked );
			_Event( QM_CHANGED );
		}
		PlayLocalSound( sound );
	}

	return sound != NULL;
}

bool CMenuCheckBox::KeyDown( int key )
{
	if( iFlags & QMF_GRAYED )
		return false;

	const char	*sound = 0;

	if( UI::Key::IsLeftMouse( key ) && FBitSet( iFlags, QMF_HASMOUSEFOCUS ))
		sound = uiStatic.sounds[SND_GLOW];
	else if( UI::Key::IsEnter( key ) && !FBitSet( iFlags, QMF_MOUSEONLY ))
		sound = uiStatic.sounds[SND_GLOW];

	if( sound )
	{
		_Event( QM_PRESSED );
		if( bChangeOnPressed )
		{
			bChecked = !bChecked;	// apply on release
			SetCvarValue( bChecked );
			_Event( QM_CHANGED );
		}
		PlayLocalSound( sound );
	}

	return sound != NULL;
}


/*
=================
CMenuCheckBox::Draw
=================
*/
void CMenuCheckBox::Draw( void )
{
	const bool isFocused = ( this == m_pParent->ItemAtCursor() ) || ( iFlags & ( QMF_HASMOUSEFOCUS | QMF_HASKEYBOARDFOCUS ) );
	const bool isGrayed = ( iFlags & QMF_GRAYED ) != 0;

	unsigned int textCol = isGrayed ? 0xFF7B8CA3 : ( isFocused ? 0xFFFFFFFF : 0xFFE0E8F2 );
	unsigned int bgCol   = isGrayed ? 0x99121924 : 0xCC161F2D;
	unsigned int bdrCol  = isGrayed ? 0xFF334358 : ( isFocused ? 0xFFF5A623 : ( bChecked ? 0xFFC4851C : 0xFF334763 ) );

	int baseDim = ( m_scSize.w < m_scSize.h ) ? m_scSize.w : m_scSize.h;
	int boxSize = baseDim - (int)( 4 * uiStatic.scaleY );
	if( boxSize < 16 ) boxSize = 16;
	int boxY = m_scPos.y + ( m_scSize.h - boxSize ) / 2;
	Point boxPos( m_scPos.x, boxY );
	Size boxSz( boxSize, boxSize );

	UI_FillRect( boxPos, boxSz, bgCol );
	UI_DrawRectangleExt( boxPos, boxSz, bdrCol, 1 );

	if( bChecked )
	{
		int pad = boxSize / 4;
		if( pad < 3 ) pad = 3;
		unsigned int fillCol = isGrayed ? 0xFF55667C : ( isFocused ? 0xFFFFBA3D : 0xFFF5A623 );
		UI_FillRect( boxPos.x + pad, boxPos.y + pad, boxSz.w - pad * 2, boxSz.h - pad * 2, fillCol );
	}

	int textW = m_scTextSize.w + 20;
	if( textW < 100 ) textW = 100;
	uint textflags = ( iFlags & QMF_DROPSHADOW ? ETF_SHADOW : 0 ) | ETF_NOSIZELIMIT | ETF_FORCECOL;
	UI_DrawString( isFocused ? uiStatic.hBoldFont : font,
		Point( m_scPos.x + boxSize + (int)( 12 * uiStatic.scaleX ), m_scPos.y ),
		Size( textW, m_scSize.h ),
		szName, textCol, m_scChSize, QM_LEFT, textflags );
}

void CMenuCheckBox::UpdateEditable()
{
	bChecked = !!CvarValue();
}
