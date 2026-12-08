/*

	PROJECT:		mod_sa
	LICENSE:		See LICENSE in the top level directory
	COPYRIGHT:		Copyright we_sux, BlastHack

	mod_sa is available from https://github.com/BlastHackNet/mod_s0beit_sa/

	mod_sa is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.

	mod_sa is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with mod_sa.  If not, see <http://www.gnu.org/licenses/>.

*/
#ifndef _D3DRENDER_H
#define _D3DRENDER_H

#include <d3d9.h>
#include "../sys/SRString.hpp"
#include "color.h"

class CD3DFont;
class CD3DRender;

// FVF Macros
#define D3DFVF_BITMAPFONT ( D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1 )
#define D3DFVF_PRIMITIVES ( D3DFVF_XYZRHW | D3DFVF_DIFFUSE )

typedef struct d3dvertex_s {
	float x, y, z, rhw;
	DWORD color;
	float tu, tv;
} d3dvertex_s;

// Initialization Macros
#undef SAFE_RELEASE
#define SAFE_RELEASE( d ) \
	if ( d ) { \
		d->Release(); \
		d = NULL; \
	}

#define D3DFVF_XYZ 0x002
#define D3DFVF_RESERVED1 0x020
#define D3DFVF_DIFFUSE 0x040
#define D3DFVF_SPECULAR 0x080
#define D3DFVF_TEX1 0x100
#define D3DFVF_LVERTEX ( D3DFVF_XYZ | D3DFVF_RESERVED1 | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX1 )

typedef float D3DVALUE, *LPD3DVALUE;

typedef struct D3DLVERTEX {
	union {
		D3DVALUE x; /* Homogeneous coordinates */
		D3DVALUE dvX;
	};
	union {
		D3DVALUE y;
		D3DVALUE dvY;
	};
	union {
		D3DVALUE z;
		D3DVALUE dvZ;
	};
	DWORD dwReserved;
	union {
		D3DCOLOR color; /* Vertex color */
		D3DCOLOR dcColor;
	};
	union {
		D3DCOLOR specular; /* Specular component of vertex */
		D3DCOLOR dcSpecular;
	};
	union {
		D3DVALUE tu; /* Texture coordinates */
		D3DVALUE dvTU;
	};
	union {
		D3DVALUE tv;
		D3DVALUE dvTV;
	};
} D3DLVERTEX, *LPD3DLVERTEX;

class CD3DBaseRender {
public:
	CD3DBaseRender();
	~CD3DBaseRender();

	static HRESULT BeginRender();
	static HRESULT EndRender();

protected:
	static HRESULT Initialize( class IDirect3DDevice9 *pD3Ddev );
	static HRESULT Invalidate();

	static HRESULT CreateStates();
	static HRESULT DeleteStates();

	static class IDirect3DDevice9 *m_pD3Ddev;
	static class IDirect3DStateBlock9 *m_pD3DstateDraw;
	static class IDirect3DStateBlock9 *m_pD3DstateNorm;

	static int m_renderCount;
	static int m_numShared;
	static bool m_statesOK;
};

struct stColorTag {
	D3DCOLOR _color;
	bool _alpha;
	bool _valid;
};

struct stFontInfo {
	class IDirect3DTexture9 *m_pD3Dtex;
	class IDirect3DVertexBuffer9 *m_pD3Dbuf;
	int m_chrSpacing;
	float m_fTexCoords[224][4];
	float m_fChrHeight;

	stFontInfo() {
		m_pD3Dtex	 = nullptr;
		m_pD3Dbuf	 = nullptr;
		m_chrSpacing = 0;
		memset( m_fTexCoords, 0, sizeof( float ) * 224 * 4 );
		m_fChrHeight = 0.0;
	}
	~stFontInfo() { Release(); }
	void Release() {
		SAFE_RELEASE( this->m_pD3Dtex );
		SAFE_RELEASE( this->m_pD3Dbuf );
	}
};

enum eFontType { eFt_regular, eFt_bold, eFt_italic, eFt_under, eFt_strike };

stColorTag GetColorTag( std::string_view text, size_t maxLen );
bool isChangeType( std::string_view text, eFontType &type );

class CD3DFont : public CD3DBaseRender {
	friend class hookIDirect3DDevice9;

public:
	CD3DRender *m_pRender;

	CD3DFont( const char *szFontName, int fontHeight, bool isBorder, eFontType defaultType = eFt_regular );
	~CD3DFont();

	HRESULT Print( float x, float y, SRColor color, std::string_view text, bool noFormat = false );
	HRESULT PrintShadow( float x, float y, SRColor color, std::string_view text, bool noFormat = false );

	float DrawLength( std::string_view text, bool noFormat = false );
	size_t GetCharPos( std::string_view text, float x, bool noFormat = false );
	float DrawHeight();

	bool setType( eFontType type );
	bool setDefaultType( eFontType defaultType );
	eFontType defaultType();

protected:
	HRESULT Initialize( class IDirect3DDevice9 *pD3Ddev );
	HRESULT Invalidate();

private:
	HRESULT Initialize( stFontInfo *font, eFontType type );
	bool setActiveFont( eFontType type );
	HRESULT CreateVertexBuffers();
	HRESULT DeleteVertexBuffers();

	char m_szFontName[31 + 1];
	int m_fontHeight;
	bool m_isBorder;
	bool m_isShadow;
	bool m_isReady;

	DWORD m_maxTriangles;

	int m_texWidth, m_texHeight;

	stFontInfo *m_font_R;
	stFontInfo *m_font_B;
	stFontInfo *m_font_I;
	stFontInfo *m_font_U;
	stFontInfo *m_font_S;
	stFontInfo *m_font;
	eFontType m_type;
	eFontType m_defaultType;
	bool m_isInit;
};

class CD3DRender : public CD3DBaseRender {
	friend class CD3DFont;
	friend class SRTexture;
	friend class hookIDirect3DDevice9;

public:
	CD3DRender( int numVertices );
	~CD3DRender();

	HRESULT Begin( D3DPRIMITIVETYPE primType );
	HRESULT End();

	HRESULT D3DColor( SRColor color );
	void D3DBindTexture( IDirect3DTexture9 * );
	void D3DTexCoord2f( float u, float v );
	HRESULT D3DVertex2f( float x, float y );

	void D3DTexQuad( float sx, float sy, float ex, float ey, float su = 0.0f, float sv = 0.0f,
					 float eu = 1.0f, float ev = 1.0f );
	void D3DBox( float x, float y, float w, float h, SRColor color );
	void D3DBoxi( int x, int y, int w, int h, SRColor color, int maxW );
	void D3DBoxBorder( float x, float y, float w, float h, SRColor border_color, SRColor color );
	void D3DBoxBorderi( int x, int y, int w, int h, SRColor border_color, SRColor color );
	void D3DLine( int x, int y, int x2, int y2, SRColor color );
	bool DrawLine( const struct D3DXVECTOR3 &a, const struct D3DXVECTOR3 &b, SRColor color );

protected:
	HRESULT Initialize( IDirect3DDevice9 *pD3Ddev );
	HRESULT Invalidate();

private:
	D3DPRIMITIVETYPE m_primType;
	IDirect3DVertexBuffer9 *m_pD3Dbuf;
	d3dvertex_s *m_pVertex;

	DWORD m_color;
	float m_tu, m_tv;
	class IDirect3DTexture9 *m_texture;
	int m_maxVertex;
	int m_curVertex;

	bool m_canRender;
	bool m_isInit;
};
#endif
