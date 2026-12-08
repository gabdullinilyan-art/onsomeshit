#include "texture.h"
#include <assert.h>
#include <d3dx9.h>
#ifndef DXSDK_FOR_VS
#	include <dxerr9.h>
#else
#	include <DxErr.h>
#endif

template<typename T> bool safe_release( T &d ) {
	if ( d != nullptr ) {
		d->Release();
		d = nullptr;
		return true;
	}

	return false;
}

SRTexture::SRTexture( int width, int height ) {
	textureSize = { width, height };
	isReleased = true;
	isRenderToTexture = false;
	kIsCalledFirstInitialize = false;
	render = new CD3DRender( 256 );
	// 	textureIsInit = false;
	pTexture = nullptr;
	PP1S = nullptr;
	DS = nullptr;
	_rx = _ry = _rz = 0.0f;
}

SRTexture::~SRTexture() {
	if ( !isReleased ) {
		Release();
	}

	//	safe_release( pTexture );
}

void SRTexture::Release() {
	if ( isReleased ) {
		return;
	}

	if ( isRenderToTexture ) {
		End();
	}

	safe_release( DS );
	safe_release( pTexture );

	render->Invalidate();
	isReleased = true;
	// 	textureIsInit = false;

	onReleased();
}

void SRTexture::Initialize( IDirect3DDevice9 *pDevice ) {
	if ( pDevice != nullptr ) {
		this->pDevice = pDevice;
	}

	if ( !isReleased ) {
		return;
	}

	isReleased = false;
	render->Initialize( this->pDevice );

	HRESULT hr = this->pDevice->CreateTexture( textureSize.x, textureSize.y, 1, D3DUSAGE_RENDERTARGET,
											   D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &pTexture, NULL );

	pTexture->GetSurfaceLevel( 0, &PP1S );
	PP1S->Release();

	this->pDevice->CreateDepthStencilSurface( textureSize.x, textureSize.y, D3DFMT_D24X8, D3DMULTISAMPLE_NONE,
											  0, FALSE, &DS, NULL );

	onInitialized();
}

bool SRTexture::Draw( IDirect3DTexture9 *texture, int X, int Y, int W, int H ) {
	if ( isReleased ) {
		return false;
	}

	if ( W == 0 ) {
		W = textureSize.x;
	}

	if ( H == 0 ) {
		H = textureSize.y;
	}

	if ( SUCCEEDED( render->Begin( D3DPT_TRIANGLELIST ) ) ) {
		render->D3DColor( eCdWhite );
		render->D3DBindTexture( texture );

		// I
		float dX = 0, dY = 0;
		float Xn = X, Yn = Y;

		dX += _ry;
		dY += _ry * 2.0f;
		Xn = X + dX * cosf( _rz ) - dY * sinf( _rz );
		Yn = Y + dX * sinf( _rz ) + dY * cosf( _rz );

		render->D3DTexCoord2f( 0.0, 0.0 );
		render->D3DVertex2f( Xn, Yn );

		dX = W;
		dY = 0;

		dX -= ( _rx * 2.0f + _ry );
		dY += ( _rx + _ry * 2.0f );
		Xn = X + dX * cosf( _rz ) - dY * sinf( _rz );
		Yn = Y + dX * sinf( _rz ) + dY * cosf( _rz );

		render->D3DTexCoord2f( 1.0, 0.0 );
		render->D3DVertex2f( Xn, Yn );

		dX = 0;
		dY = H;

		Xn = X + dX * cosf( _rz ) - dY * sinf( _rz );
		Yn = Y + dX * sinf( _rz ) + dY * cosf( _rz );

		render->D3DTexCoord2f( 0.0, 1.0 );
		render->D3DVertex2f( Xn, Yn );

		// II
		dX = 0;
		dY = H;

		Xn = X + dX * cosf( _rz ) - dY * sinf( _rz );
		Yn = Y + dX * sinf( _rz ) + dY * cosf( _rz );

		render->D3DTexCoord2f( 0.0, 1.0 );
		render->D3DVertex2f( Xn, Yn );

		dX = W;
		dY = 0;

		dX -= ( _rx * 2.0f + _ry );
		dY += ( _rx + _ry * 2.0f );
		Xn = X + dX * cosf( _rz ) - dY * sinf( _rz );
		Yn = Y + dX * sinf( _rz ) + dY * cosf( _rz );

		render->D3DTexCoord2f( 1.0, 0.0 );
		render->D3DVertex2f( Xn, Yn );

		dX = W;
		dY = H;

		dX -= _rx * 2.0f;
		dY -= _rx;
		Xn = X + dX * cosf( _rz ) - dY * sinf( _rz );
		Yn = Y + dX * sinf( _rz ) + dY * cosf( _rz );

		render->D3DTexCoord2f( 1.0, 1.0 );
		render->D3DVertex2f( Xn, Yn );

		render->End();
		return true;
	}

	return false;
}

void SRTexture::ReInit( const int width, const int height ) {
	Release();
	safe_release( pTexture );
	textureSize = { width, height };
	// 	textureIsInit = false;
	PP1S = nullptr;
	Initialize();
}

void SRTexture::Begin() {
	if ( isReleased ) {
		return;
	}

	if ( isRenderToTexture ) {
		return;
	}

	if ( !SUCCEEDED( render->BeginRender() ) ) {
		return;
	}

	pDevice->GetRenderTarget( 0, &OldRT );
	pDevice->GetDepthStencilSurface( &OldDS );

	pTexture->GetSurfaceLevel( 0, &PP1S ); // КАКОГО ХУЯ ОНО КРАШИТ?
	PP1S->Release();

	pDevice->SetDepthStencilSurface( DS );
	pDevice->SetRenderTarget( 0, PP1S );

	isRenderToTexture = true;
}

void SRTexture::End() {
	if ( isReleased ) {
		return;
	}

	if ( !isRenderToTexture ) {
		return;
	}

	pDevice->SetRenderTarget( 0, OldRT );
	pDevice->SetDepthStencilSurface( OldDS );

	safe_release( OldRT );
	safe_release( OldDS );

	render->EndRender();
	isRenderToTexture = false;
}

bool SRTexture::Clear() {
	if ( isReleased ) {
		return false;
	}

	if ( !isRenderToTexture ) {
		return false;
	}

	pDevice->Clear( 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0, 1.0f, 0 );

	return true;
}

HRESULT SRTexture::Save( std::string_view fileName ) {
	if ( isReleased ) {
		return E_FAIL;
	}

	return D3DXSaveTextureToFileA( fileName.data(), D3DXIFF_JPG, pTexture, NULL );
}

HRESULT SRTexture::Save( ID3DXBuffer *buffer ) {
	if ( isReleased ) {
		return E_FAIL;
	}

	return D3DXSaveTextureToFileInMemory( &buffer, D3DXIFF_JPG, pTexture, NULL );
}

void SRTexture::setRotX( float rx ) {
	_rx = textureSize.x - ( cosf( rx ) * textureSize.x );
}

void SRTexture::setRotY( float ry ) {
	_ry = textureSize.y - ( sinf( ry ) * textureSize.y );
}

void SRTexture::setRotZ( float rz ) {
	_rz = rz;
}

float SRTexture::rotX() {
	return _rx;
}

float SRTexture::rotY() {
	return _ry;
}

float SRTexture::rotZ() {
	return _rz;
}

bool SRTexture::Render( const int X, const int Y, int W, int H ) {
	if ( isRenderToTexture ) {
		return false;
	}

	if ( !kIsCalledFirstInitialize ) {
		kIsCalledFirstInitialize = true;
		onInitialized();
	}

	return Draw( pTexture, X, Y, W, H );
}

IDirect3DTexture9 *SRTexture::GetTexture() {
	if ( isReleased ) {
		// throw "Texture is released";
		return nullptr;
	}

	return this->pTexture;
}

POINT SRTexture::GetSize() {
	return textureSize;
}
