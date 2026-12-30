/*
SpinControl.h - spin selector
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
#include "SpinControl.h"
#include "Utils.h"
#include "Scissor.h"

CMenuSpinControl::CMenuSpinControl()  : BaseClass(), bWrapAround( false ), m_szBackground(),
		m_szLeftArrow(), m_szRightArrow(), m_szLeftArrowFocus(), m_szRightArrowFocus(),
		m_flMinValue(0), m_flMaxValue(1), m_flCurValue(0), m_flRange(0.1), m_pModel( NULL ),
		m_iFloatPrecision(0)
{
	m_szBackground = 0;
	m_szLeftArrow = UI_LEFTARROW;
	m_szLeftArrowFocus = UI_LEFTARROWFOCUS;
	m_szRightArrow = UI_RIGHTARROW;
	m_szRightArrowFocus = UI_RIGHTARROWFOCUS;
	m_szDisplay[0] = 0;

	eTextAlignment = QM_CENTER;
	eFocusAnimation = QM_HIGHLIGHTIFFOCUS;
	iFlags |= QMF_DROPSHADOW;
}

/*
=================
CMenuSpinControl::Init
=================
*/
void CMenuSpinControl::VidInit( void )
{
	colorBase.SetDefault( uiColorHelp );

	BaseClass::VidInit();
}

bool CMenuSpinControl::KeyDown( int key )
{
	if( iFlags & QMF_GRAYED )
		return false;

	const char *sound = 0;

	if( UI::Key::IsLeftArrow( key ) && !FBitSet( iFlags, QMF_MOUSEONLY ))
		sound = MoveLeft();
	else if( UI::Key::IsRightArrow( key ) && !FBitSet( iFlags, QMF_MOUSEONLY ))
		sound = MoveRight();

	if( sound )
	{
		_Event( QM_PRESSED );
		if( sound != uiStatic.sounds[SND_BUZZ] )
		{
			Display();
			_Event( QM_CHANGED );
		}
		PlayLocalSound( sound );
	}
	return sound != NULL;
}

/*
=================
CMenuSpinControl::Key
=================
*/
bool CMenuSpinControl::KeyUp( int key )
{
	if( iFlags & QMF_GRAYED )
		return false;

	const char *sound = 0;
	Size arrow;
	Point left, right;

	if( UI::Key::IsLeftMouse( key ) && FBitSet( iFlags, QMF_HASMOUSEFOCUS ))
	{
		// Exact same arrow geometry as Draw()
		arrow.w = m_scSize.h;
		arrow.h = m_scSize.h;
		if( arrow.w > m_scSize.w / 3 ) arrow.w = m_scSize.w / 3;

		left.x = m_scPos.x;
		left.y = m_scPos.y;
		right.x = m_scPos.x + m_scSize.w - arrow.w;
		right.y = m_scPos.y;

		if( UI_CursorInRect( left, arrow ))
			sound = MoveLeft();
		else if( UI_CursorInRect( right, arrow ))
			sound = MoveRight();
	}

	if( sound )
	{
		_Event( QM_RELEASED );
		if( sound != uiStatic.sounds[SND_BUZZ] )
		{
			Display();
			_Event( QM_CHANGED );
		}
		PlayLocalSound( sound );
	}
	return sound != NULL;
}

/*
=================
CMenuSpinControl::Draw
=================
*/
void CMenuSpinControl::Draw( void )
{
	const bool isGrayed = ( iFlags & QMF_GRAYED ) != 0;
	const bool isFocused = !isGrayed && ( ( this == m_pParent->ItemAtCursor() ) || ( iFlags & ( QMF_HASMOUSEFOCUS | QMF_HASKEYBOARDFOCUS ) ) );
	uint textflags = ( iFlags & QMF_DROPSHADOW ) ? ETF_SHADOW : 0;

	if( szStatusText && iFlags & QMF_NOTIFY )
	{
		Point coord;
		coord.x = m_scPos.x + m_scSize.w + 16 * uiStatic.scaleX;
		coord.y = m_scPos.y + m_scSize.h / 2 - EngFuncs::ConsoleCharacterHeight() / 2;

		int r, g, b;
		UnpackRGB( r, g, b, uiColorHelp );
		EngFuncs::DrawSetTextColor( r, g, b );
		EngFuncs::DrawConsoleString( coord, szStatusText );
	}

	// Clean label above control matching Slider & Field spacing
	if( szName && szName[0] )
	{
		int labelY = m_scPos.y - (int)( m_scChSize * 1.15f );
		unsigned int labelCol = isGrayed ? 0xFF7B8CA3 : ( isFocused ? 0xFFFFFFFF : 0xFFD4DFEE );
		UI_DrawString( font, m_scPos.x, labelY, m_scSize.w, m_scChSize, szName, labelCol, m_scChSize, QM_LEFT, textflags | ETF_FORCECOL );
	}

	// Unified vector arrow & center geometry (matches KeyUp exactly)
	Size arrow;
	arrow.w = m_scSize.h;
	arrow.h = m_scSize.h;
	if( arrow.w > m_scSize.w / 3 ) arrow.w = m_scSize.w / 3;

	Point left( m_scPos.x, m_scPos.y );
	Point right( m_scPos.x + m_scSize.w - arrow.w, m_scPos.y );
	Point scCenterPos( m_scPos.x + arrow.w, m_scPos.y );
	Size  scCenterBox( m_scSize.w - arrow.w * 2, m_scSize.h );
	if( scCenterBox.w < 1 ) scCenterBox.w = 1;

	bool leftHover  = !isGrayed && UI_CursorInRect( left, arrow );
	bool rightHover = !isGrayed && UI_CursorInRect( right, arrow );

	unsigned int bgCol      = isGrayed ? 0x8010161F : ( isFocused ? 0xE6182233 : 0xCC131B28 );
	unsigned int borderCol  = isGrayed ? 0xFF283446 : ( isFocused ? 0xFFF5A623 : 0xFF2B3A50 );
	unsigned int valCol     = isGrayed ? 0xFF6B7B90 : ( isFocused ? 0xFFFFFFFF : 0xFFE6EDF5 );
	unsigned int lBtnBg     = isGrayed ? 0x8010161F : ( leftHover  ? 0xE62E2414 : 0xCC1A2536 );
	unsigned int rBtnBg     = isGrayed ? 0x8010161F : ( rightHover ? 0xE62E2414 : 0xCC1A2536 );
	unsigned int lArrowCol  = isGrayed ? 0xFF55667C : ( leftHover  ? 0xFFF5A623 : ( isFocused ? 0xFFE6EDF5 : 0xFF9FB0C7 ) );
	unsigned int rArrowCol  = isGrayed ? 0xFF55667C : ( rightHover ? 0xFFF5A623 : ( isFocused ? 0xFFE6EDF5 : 0xFF9FB0C7 ) );

	// Center box
	UI_FillRect( scCenterPos, scCenterBox, bgCol );
	// Left & right arrow buttons
	UI_FillRect( left, arrow, lBtnBg );
	UI_FillRect( right, arrow, rBtnBg );

	// Subtle dividers between arrows and center box
	UI_FillRect( scCenterPos.x, m_scPos.y, 1, m_scSize.h, borderCol );
	UI_FillRect( right.x, m_scPos.y, 1, m_scSize.h, borderCol );

	// Outer border
	UI_DrawRectangleExt( m_scPos, m_scSize, borderCol, 1 );

	// Arrow glyphs
	UI_DrawString( uiStatic.hBoldFont, left, arrow, "<", lArrowCol, m_scChSize, QM_CENTER, ETF_FORCECOL );
	UI_DrawString( uiStatic.hBoldFont, right, arrow, ">", rArrowCol, m_scChSize, QM_CENTER, ETF_FORCECOL );

	// Center value text (clipped inside center box)
	UI::Scissor::PushScissor( scCenterPos, scCenterBox );
	UI_DrawString( isFocused ? uiStatic.hBoldFont : font, scCenterPos, scCenterBox, m_szDisplay, valCol, m_scChSize, eTextAlignment, textflags | ETF_FORCECOL );
	UI::Scissor::PopScissor();
}

const char *CMenuSpinControl::MoveLeft()
{
	const char *sound;

	if( m_flCurValue > m_flMinValue )
	{
		m_flCurValue -= m_flRange;
		if( m_flCurValue < m_flMinValue )
			m_flCurValue = m_flMinValue;
		sound = uiStatic.sounds[SND_MOVE];
	}
	else if( bWrapAround && m_flMaxValue > m_flMinValue )
	{
		m_flCurValue = m_flMaxValue;
		sound = uiStatic.sounds[SND_MOVE];
	}
	else sound = uiStatic.sounds[SND_BUZZ];

	return sound;
}

const char *CMenuSpinControl::MoveRight()
{
	const char *sound;

	if( m_flCurValue < m_flMaxValue )
	{
		m_flCurValue += m_flRange;
		if( m_flCurValue > m_flMaxValue )
			m_flCurValue = m_flMaxValue;
		sound = uiStatic.sounds[SND_MOVE];
	}
	else if( bWrapAround && m_flMaxValue > m_flMinValue )
	{
		m_flCurValue = m_flMinValue;
		sound = uiStatic.sounds[SND_MOVE];
	}
	else sound = uiStatic.sounds[SND_BUZZ];

	return sound;
}

void CMenuSpinControl::UpdateEditable()
{
	switch( m_eType )
	{
	case CVAR_STRING:
		SetCurrentValue( CvarString() );
		break;
	case CVAR_VALUE:
		SetCurrentValue( CvarValue() );
		break;
	}
}

void CMenuSpinControl::Setup( float minValue, float maxValue, float range )
{
	m_flMinValue = minValue;
	m_flMaxValue = maxValue;
	m_flRange = range;
}

void CMenuSpinControl::Setup( CMenuBaseArrayModel *model )
{
	m_pModel = model;
	m_flMinValue = 0;
	m_flMaxValue = model->GetRows() - 1;
	m_flRange = 1;
}

void CMenuSpinControl::SetCurrentValue( float curValue )
{
	bool notify = m_flCurValue != curValue;
	m_flCurValue = curValue;
	Display();

	if( notify ) _Event( QM_CHANGED );
}

void CMenuSpinControl::SetCurrentValue( const char *stringValue )
{
	ASSERT( m_pModel );

	if( !m_pModel )
		return;

	float oldValue = m_flCurValue;

	for( int i = 0; i <= (int)m_flMaxValue; i++ )
	{
		if( !strcmp( m_pModel->GetText( i ), stringValue ) )
		{
			m_flCurValue = i;
			Display();
			return;
		}
	}

	m_flCurValue = -1;
	SetCvarString( stringValue );
	ForceDisplayString( stringValue );

	if( oldValue != m_flCurValue )
		_Event( QM_CHANGED );
}

void CMenuSpinControl::SetDisplayPrecision( short precision )
{
	m_iFloatPrecision = precision;
}

void CMenuSpinControl::Display()
{
	if( !m_pModel )
	{
		SetCvarValue( m_flCurValue );

		snprintf( m_szDisplay, sizeof( m_szDisplay ), "%.*f", m_iFloatPrecision, m_flCurValue );
	}
	else
	{
		ASSERT( m_flCurValue >= m_flMinValue && m_flCurValue <= m_flMaxValue );
		const char *stringValue = m_pModel->GetText( (int)m_flCurValue );

		switch( m_eType )
		{
		case CVAR_STRING: SetCvarString( stringValue ); break;
		case CVAR_VALUE: SetCvarValue( m_flCurValue ); break;
		}

		Q_strncpy( m_szDisplay, stringValue, sizeof( m_szDisplay ));
	}
}

void CMenuSpinControl::ForceDisplayString( const char *display )
{
	Q_strncpy( m_szDisplay, display, sizeof( m_szDisplay ));
}
