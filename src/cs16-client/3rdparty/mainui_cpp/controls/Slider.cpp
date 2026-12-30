/*
Slider.h - slider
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
#include "Slider.h"
#include "Utils.h"

CMenuSlider::CMenuSlider() : BaseClass(), m_flMinValue(), m_flMaxValue(), m_flCurValue(),
	m_flDrawStep(), m_iNumSteps(), m_flRange(), m_iKeepSlider()
{
	m_iSliderOutlineWidth = 6;

	size.w = 200;
	size.h = 2 + m_iSliderOutlineWidth * 2;

	m_flRange = 1.0f;

	eFocusAnimation = QM_HIGHLIGHTIFFOCUS;

	SetCharSize( QM_DEFAULTFONT );

	imgSlider = UI_SLIDER_MAIN;

	iFlags |= QMF_DROPSHADOW;
}

/*
=================
CMenuSlider::Init
=================
*/
void CMenuSlider::VidInit(  )
{
	if( m_flRange < 0.001f )
		m_flRange = 0.001f;

	colorBase.SetDefault( uiColorWhite );
	colorFocus.SetDefault( uiColorWhite );

	BaseClass::VidInit();

	// scale the center box
	m_scCenterBox.w = 40 * uiStatic.scaleX;
	m_scCenterBox.h = m_scSize.h - m_iSliderOutlineWidth * 2;

	m_iNumSteps = (m_flMaxValue - m_flMinValue) / m_flRange + 1;
	m_flDrawStep = (float)(m_scSize.w - m_iSliderOutlineWidth - m_scCenterBox.w) / (float)m_iNumSteps;
}

bool CMenuSlider::KeyUp( int key )
{
	if( m_iKeepSlider )
	{
		// tell menu about changes
		SetCvarValue( m_flCurValue );
		_Event( QM_CHANGED );
		m_iKeepSlider = false; // button released
	}
	return true;

}

/*
=================
CMenuSlider::Key
=================
*/
bool CMenuSlider::KeyDown( int key )
{
	if( UI::Key::IsLeftMouse( key ))
	{
		if( !UI_CursorInRect( m_scPos, m_scSize ) )
		{
			m_iKeepSlider = false;
			return true;
		}

		m_iKeepSlider = true;

		// immediately move slider into specified place
		int	dist, numSteps;

		dist = uiStatic.cursorX - (m_scPos.x + m_iSliderOutlineWidth + m_scCenterBox.w);
		numSteps = floor(dist / m_flDrawStep);
		m_flCurValue = bound( m_flMinValue, numSteps * m_flRange + m_flMinValue, m_flMaxValue );

		// tell menu about changes
		SetCvarValue( m_flCurValue );
		_Event( QM_CHANGED );

		return true;
	}
	else if( UI::Key::IsLeftArrow( key ))
	{
		m_flCurValue -= m_flRange;

		if( m_flCurValue < m_flMinValue )
		{
			m_flCurValue = m_flMinValue;
			PlayLocalSound( uiStatic.sounds[SND_BUZZ] );
			return true;
		}

		// tell menu about changes
		SetCvarValue( m_flCurValue );
		_Event( QM_CHANGED );

		PlayLocalSound( uiStatic.sounds[SND_KEY] );
		return true;
	}
	else if( UI::Key::IsRightArrow( key ))
	{
		m_flCurValue += m_flRange;

		if( m_flCurValue > m_flMaxValue )
		{
			m_flCurValue = m_flMaxValue;
			PlayLocalSound( uiStatic.sounds[SND_BUZZ] );
			return true;
		}

		// tell menu about changes
		SetCvarValue( m_flCurValue );
		_Event( QM_CHANGED );
		PlayLocalSound( uiStatic.sounds[SND_KEY] );
		return true;
	}

	return false;
}

/*
=================
CMenuSlider::Draw
=================
*/
void CMenuSlider::Draw( void )
{
	if( m_iKeepSlider )
	{
		if( !UI_CursorInRect( m_scPos.x - 20, m_scPos.y - 40, m_scSize.w + 40, m_scSize.h + 80 ) )
			m_iKeepSlider = false;
		else
		{
			float denom = ( m_scSize.w > 1 ) ? (float)m_scSize.w : 1.0f;
			float frac = (float)( uiStatic.cursorX - m_scPos.x ) / denom;
			frac = bound( 0.0f, frac, 1.0f );
			float raw = m_flMinValue + frac * ( m_flMaxValue - m_flMinValue );
			if( m_flRange > 0.0f )
				raw = floor( ( raw - m_flMinValue ) / m_flRange + 0.5f ) * m_flRange + m_flMinValue;
			m_flCurValue = bound( m_flMinValue, raw, m_flMaxValue );

			SetCvarValue( m_flCurValue );
			_Event( QM_CHANGED );
		}
	}

	m_flCurValue = bound( m_flMinValue, m_flCurValue, m_flMaxValue );
	const bool isFocused = ( this == m_pParent->ItemAtCursor() ) || m_iKeepSlider;
	const float span = ( m_flMaxValue - m_flMinValue );
	const float frac = ( span > 0.0001f ) ? ( ( m_flCurValue - m_flMinValue ) / span ) : 0.0f;

	// Track background
	int trackH = (int)( 8 * uiStatic.scaleY );
	if( trackH < 6 ) trackH = 6;
	int trackY = m_scPos.y + ( m_scSize.h - trackH ) / 2;
	UI_FillRect( m_scPos.x, trackY, m_scSize.w, trackH, 0xCC161F2D );
	UI_DrawRectangleExt( m_scPos.x, trackY, m_scSize.w, trackH, isFocused ? 0xFF4B6485 : 0xFF2B3A50, 1 );

	// Active fill
	int fillW = (int)( frac * m_scSize.w );
	if( fillW > 0 )
		UI_FillRect( m_scPos.x, trackY, fillW, trackH, isFocused ? 0xFFFFBA3D : 0xFFF5A623 );

	// Crisp thumb handle
	int thumbW = (int)( 10 * uiStatic.scaleX );
	if( thumbW < 8 ) thumbW = 8;
	int thumbH = ( m_scSize.h > 16 ) ? m_scSize.h : 16;
	int thumbX = m_scPos.x + fillW - thumbW / 2;
	int maxOff = ( m_scSize.w > thumbW ) ? ( m_scSize.w - thumbW ) : 0;
	thumbX = bound( m_scPos.x, thumbX, m_scPos.x + maxOff );
	UI_FillRect( thumbX, m_scPos.y + ( m_scSize.h - thumbH ) / 2, thumbW, thumbH, isFocused ? 0xFFFFFFFF : 0xFFE6EDF5 );
	UI_DrawRectangleExt( thumbX, m_scPos.y + ( m_scSize.h - thumbH ) / 2, thumbW, thumbH, 0xFFF5A623, 1 );

	// Label + numeric value readout above track
	int labelY = m_scPos.y - (int)( m_scChSize * 1.15f );
	unsigned int labelCol = isFocused ? 0xFFFFFFFF : 0xFFBAC8DB;
	if( szName && szName[0] )
	{
		UI_DrawString( font, m_scPos.x, labelY, m_scSize.w, m_scChSize, szName, labelCol, m_scChSize, QM_LEFT, ETF_SHADOW | ETF_FORCECOL | ETF_NOSIZELIMIT );
	}

	char valBuf[32];
	if( m_flRange < 0.05f )
		snprintf( valBuf, sizeof( valBuf ), "%.3f", m_flCurValue );
	else if( m_flRange < 0.99f )
		snprintf( valBuf, sizeof( valBuf ), "%.2f", m_flCurValue );
	else
		snprintf( valBuf, sizeof( valBuf ), "%d", (int)floor( m_flCurValue + 0.5f ) );

	UI_DrawString( uiStatic.hSmallFont, m_scPos.x, labelY, m_scSize.w, m_scChSize, valBuf,
		isFocused ? 0xFFF5A623 : 0xFF9FB0C7, UI_SMALL_CHAR_HEIGHT * uiStatic.scaleY, QM_RIGHT, ETF_FORCECOL | ETF_NOSIZELIMIT );
}

void CMenuSlider::UpdateEditable()
{
	float flValue = CvarValue();

	m_flCurValue = flValue;
}
