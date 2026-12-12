#include "proxydirectx.h"
#include <imgui.h>

#include "d3drender.h"
#include "imgui/examples/imgui_impl_dx9.h"
#include "imgui/examples/imgui_impl_win32.h"
#include "texture.h"
#include <base.h>
#include <sys/SRDescent.h>

hookIDirect3DDevice9::hookIDirect3DDevice9( IDirect3DDevice9 *pOriginal ) {
	origIDirect3DDevice9 = pOriginal;
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO &io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
	ImGui_ImplWin32_Init( g_vars.hwnd );
	ImGui_ImplDX9_Init( origIDirect3DDevice9 );
	ImGui::StyleColorsLight();
}

hookIDirect3DDevice9::~hookIDirect3DDevice9( void ) {
	d3d9_destroy();
	if ( *reinterpret_cast<IDirect3DDevice9 **>( 0xC97C28 ) == this )
		*reinterpret_cast<IDirect3DDevice9 **>( 0xC97C28 ) = origIDirect3DDevice9;
}

bool hookIDirect3DDevice9::d3d9_destroy() {
	ImGui_ImplDX9_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
	if ( *reinterpret_cast<IDirect3DDevice9 **>( 0xC97C28 ) != this ) {
		*reinterpret_cast<size_t **>( this ) = *reinterpret_cast<size_t **>( origIDirect3DDevice9 );
		return false;
	}
	return true;
}

HRESULT hookIDirect3DDevice9::QueryInterface( REFIID riid, void **ppvObj ) {
	onQueryInterface( riid, ppvObj );
	*ppvObj = NULL;
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->QueryInterface( riid, ppvObj );
	if ( _hookResult.Hresult == NOERROR ) *ppvObj = this;
	return _hookResult.Hresult;
}

ULONG hookIDirect3DDevice9::AddRef() {
	onAddRef();
	if ( !isHooked() ) _hookResult.Ulong = origIDirect3DDevice9->AddRef();
	return _hookResult.Ulong;
}

ULONG hookIDirect3DDevice9::Release() {
	onRelease();
	if ( !isHooked() ) _hookResult.Ulong = origIDirect3DDevice9->Release();
	if ( _hookResult.Ulong == 0 ) delete ( this );
	return _hookResult.Ulong;
}

HRESULT hookIDirect3DDevice9::TestCooperativeLevel() {
	onTestCooperativeLevel();
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->TestCooperativeLevel();
	return _hookResult.Hresult;
}

UINT hookIDirect3DDevice9::GetAvailableTextureMem() {
	onGetAvailableTextureMem();
	if ( !isHooked() ) _hookResult.Uint = origIDirect3DDevice9->GetAvailableTextureMem();
	return _hookResult.Uint;
}

HRESULT hookIDirect3DDevice9::EvictManagedResources() {
	onEvictManagedResources();
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->EvictManagedResources();
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetDirect3D( IDirect3D9 **ppD3D9 ) {
	onGetDirect3D( ppD3D9 );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetDirect3D( ppD3D9 );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetDeviceCaps( D3DCAPS9 *pCaps ) {
	onGetDeviceCaps( pCaps );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetDeviceCaps( pCaps );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetDisplayMode( UINT iSwapChain, D3DDISPLAYMODE *pMode ) {
	onGetDisplayMode( iSwapChain, pMode );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetDisplayMode( iSwapChain, pMode );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetCreationParameters( D3DDEVICE_CREATION_PARAMETERS *pParameters ) {
	onGetCreationParameters( pParameters );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetCreationParameters( pParameters );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetCursorProperties( UINT XHotSpot, UINT YHotSpot,
												   IDirect3DSurface9 *pCursorBitmap ) {
	onSetCursorProperties( XHotSpot, YHotSpot, pCursorBitmap );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->SetCursorProperties( XHotSpot, YHotSpot, pCursorBitmap );
	return _hookResult.Hresult;
}

void hookIDirect3DDevice9::SetCursorPosition( int X, int Y, DWORD Flags ) {
	onSetCursorPosition( X, Y, Flags );
	if ( !isHooked() ) return origIDirect3DDevice9->SetCursorPosition( X, Y, Flags );
}

BOOL hookIDirect3DDevice9::ShowCursor( BOOL bShow ) {
	onShowCursor( bShow );
	if ( !isHooked() ) _hookResult.Bool = origIDirect3DDevice9->ShowCursor( bShow );
	return _hookResult.Bool;
}

HRESULT hookIDirect3DDevice9::CreateAdditionalSwapChain( D3DPRESENT_PARAMETERS *pPresentationParameters,
														 IDirect3DSwapChain9 **pSwapChain ) {
	onCreateAdditionalSwapChain( pPresentationParameters, pSwapChain );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->CreateAdditionalSwapChain( pPresentationParameters, pSwapChain );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetSwapChain( UINT iSwapChain, IDirect3DSwapChain9 **pSwapChain ) {
	onGetSwapChain( iSwapChain, pSwapChain );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetSwapChain( iSwapChain, pSwapChain );
	return _hookResult.Hresult;
}

UINT hookIDirect3DDevice9::GetNumberOfSwapChains() {
	onGetNumberOfSwapChains();
	if ( !isHooked() ) _hookResult.Uint = origIDirect3DDevice9->GetNumberOfSwapChains();
	return _hookResult.Uint;
}

HRESULT hookIDirect3DDevice9::Reset( D3DPRESENT_PARAMETERS *pPresentationParameters ) {
	for ( auto pFont : fontList ) {
		if ( pFont != nullptr ) pFont->Invalidate();
		// else fontList.removeOne(pFont);
		else
			deque_removeOne( fontList, pFont );
	}
	for ( auto pRender : renderList ) {
		if ( pRender != nullptr ) pRender->Invalidate();
		// else renderList.removeOne(pRender);
		else
			deque_removeOne( renderList, pRender );
	}
	for ( auto pTexture : textureList ) {
		if ( pTexture != nullptr ) pTexture->Release();
		// else textureList.removeOne(pTexture);
		else
			deque_removeOne( textureList, pTexture );
	}
	ImGui_ImplDX9_InvalidateDeviceObjects();
	onPreReset();

	resetHooked();
	onReset( pPresentationParameters );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->Reset( pPresentationParameters );
	if ( _hookResult.Hresult == D3D_OK ) {
		for ( auto pFont : fontList ) {
			pFont->Initialize( origIDirect3DDevice9 );
		}
		for ( auto pRender : renderList ) {
			pRender->Initialize( origIDirect3DDevice9 );
		}
		for ( auto pTexture : textureList ) {
			pTexture->Initialize( origIDirect3DDevice9 );
		}
		ImGui_ImplDX9_CreateDeviceObjects();
		onPostReset();
	} else
		onPostResetFail();
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::Present( CONST RECT *pSourceRect, CONST RECT *pDestRect,
									   HWND hDestWindowOverride, CONST RGNDATA *pDirtyRegion ) {
	onDraw();
	// Keep the ImGui frame alive even while the game's pause/menu state is set;
	// the custom menu has its own INSERT toggle and must still be drawable.
	ImGui_ImplDX9_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
	onImGuiDraw();
	ImGui::EndFrame();
	ImGui::Render();
	ImGui_ImplDX9_RenderDrawData( ImGui::GetDrawData() );
	if ( g_class.cursor->isLocalCursorShowed() && g_class.cursor->isCursorHiden() )
		g_class.cursor->showCursor();

	resetHooked();
	onPresent( pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->Present( pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetBackBuffer( UINT iSwapChain, UINT iBackBuffer, D3DBACKBUFFER_TYPE Type,
											 IDirect3DSurface9 **ppBackBuffer ) {
	onGetBackBuffer( iSwapChain, iBackBuffer, Type, ppBackBuffer );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->GetBackBuffer( iSwapChain, iBackBuffer, Type, ppBackBuffer );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetRasterStatus( UINT iSwapChain, D3DRASTER_STATUS *pRasterStatus ) {
	onGetRasterStatus( iSwapChain, pRasterStatus );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->GetRasterStatus( iSwapChain, pRasterStatus );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetDialogBoxMode( BOOL bEnableDialogs ) {
	onSetDialogBoxMode( bEnableDialogs );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetDialogBoxMode( bEnableDialogs );
	return _hookResult.Hresult;
}

void hookIDirect3DDevice9::SetGammaRamp( UINT iSwapChain, DWORD Flags, CONST D3DGAMMARAMP *pRamp ) {
	onSetGammaRamp( iSwapChain, Flags, pRamp );
	if ( !isHooked() ) return origIDirect3DDevice9->SetGammaRamp( iSwapChain, Flags, pRamp );
}

void hookIDirect3DDevice9::GetGammaRamp( UINT iSwapChain, D3DGAMMARAMP *pRamp ) {
	onGetGammaRamp( iSwapChain, pRamp );
	if ( !isHooked() ) return origIDirect3DDevice9->GetGammaRamp( iSwapChain, pRamp );
}

HRESULT hookIDirect3DDevice9::CreateTexture( UINT Width, UINT Height, UINT Levels, DWORD Usage,
											 D3DFORMAT Format, D3DPOOL Pool, IDirect3DTexture9 **ppTexture,
											 HANDLE *pSharedHandle ) {
	onCreateTexture( Width, Height, Levels, Usage, Format, Pool, ppTexture, pSharedHandle );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->CreateTexture( Width, Height, Levels, Usage, Format, Pool,
																   ppTexture, pSharedHandle );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::CreateVolumeTexture( UINT Width, UINT Height, UINT Depth, UINT Levels,
												   DWORD Usage, D3DFORMAT Format, D3DPOOL Pool,
												   IDirect3DVolumeTexture9 **ppVolumeTexture,
												   HANDLE *pSharedHandle ) {
	onCreateVolumeTexture( Width, Height, Depth, Levels, Usage, Format, Pool, ppVolumeTexture,
						   pSharedHandle );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->CreateVolumeTexture(
			Width, Height, Depth, Levels, Usage, Format, Pool, ppVolumeTexture, pSharedHandle );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::CreateCubeTexture( UINT EdgeLength, UINT Levels, DWORD Usage, D3DFORMAT Format,
												 D3DPOOL Pool, IDirect3DCubeTexture9 **ppCubeTexture,
												 HANDLE *pSharedHandle ) {
	onCreateCubeTexture( EdgeLength, Levels, Usage, Format, Pool, ppCubeTexture, pSharedHandle );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->CreateCubeTexture( EdgeLength, Levels, Usage, Format,
																	   Pool, ppCubeTexture, pSharedHandle );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::CreateVertexBuffer( UINT Length, DWORD Usage, DWORD FVF, D3DPOOL Pool,
												  IDirect3DVertexBuffer9 **ppVertexBuffer,
												  HANDLE *pSharedHandle ) {
	onCreateVertexBuffer( Length, Usage, FVF, Pool, ppVertexBuffer, pSharedHandle );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->CreateVertexBuffer( Length, Usage, FVF, Pool,
																		ppVertexBuffer, pSharedHandle );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::CreateIndexBuffer( UINT Length, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool,
												 IDirect3DIndexBuffer9 **ppIndexBuffer,
												 HANDLE *pSharedHandle ) {
	onCreateIndexBuffer( Length, Usage, Format, Pool, ppIndexBuffer, pSharedHandle );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->CreateIndexBuffer( Length, Usage, Format, Pool,
																	   ppIndexBuffer, pSharedHandle );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::CreateRenderTarget( UINT Width, UINT Height, D3DFORMAT Format,
												  D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality,
												  BOOL Lockable, IDirect3DSurface9 **ppSurface,
												  HANDLE *pSharedHandle ) {
	onCreateRenderTarget( Width, Height, Format, MultiSample, MultisampleQuality, Lockable, ppSurface,
						  pSharedHandle );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->CreateRenderTarget(
			Width, Height, Format, MultiSample, MultisampleQuality, Lockable, ppSurface, pSharedHandle );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::CreateDepthStencilSurface( UINT Width, UINT Height, D3DFORMAT Format,
														 D3DMULTISAMPLE_TYPE MultiSample,
														 DWORD MultisampleQuality, BOOL Discard,
														 IDirect3DSurface9 **ppSurface,
														 HANDLE *pSharedHandle ) {
	onCreateDepthStencilSurface( Width, Height, Format, MultiSample, MultisampleQuality, Discard, ppSurface,
								 pSharedHandle );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->CreateDepthStencilSurface(
			Width, Height, Format, MultiSample, MultisampleQuality, Discard, ppSurface, pSharedHandle );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::UpdateSurface( IDirect3DSurface9 *pSourceSurface, CONST RECT *pSourceRect,
											 IDirect3DSurface9 *pDestinationSurface,
											 CONST POINT *pDestPoint ) {
	onUpdateSurface( pSourceSurface, pSourceRect, pDestinationSurface, pDestPoint );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->UpdateSurface( pSourceSurface, pSourceRect,
																   pDestinationSurface, pDestPoint );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::UpdateTexture( IDirect3DBaseTexture9 *pSourceTexture,
											 IDirect3DBaseTexture9 *pDestinationTexture ) {
	onUpdateTexture( pSourceTexture, pDestinationTexture );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->UpdateTexture( pSourceTexture, pDestinationTexture );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetRenderTargetData( IDirect3DSurface9 *pRenderTarget,
												   IDirect3DSurface9 *pDestSurface ) {
	onGetRenderTargetData( pRenderTarget, pDestSurface );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->GetRenderTargetData( pRenderTarget, pDestSurface );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetFrontBufferData( UINT iSwapChain, IDirect3DSurface9 *pDestSurface ) {
	onGetFrontBufferData( iSwapChain, pDestSurface );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->GetFrontBufferData( iSwapChain, pDestSurface );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::StretchRect( IDirect3DSurface9 *pSourceSurface, CONST RECT *pSourceRect,
										   IDirect3DSurface9 *pDestSurface, CONST RECT *pDestRect,
										   D3DTEXTUREFILTERTYPE Filter ) {
	onStretchRect( pSourceSurface, pSourceRect, pDestSurface, pDestRect, Filter );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->StretchRect( pSourceSurface, pSourceRect, pDestSurface, pDestRect, Filter );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::ColorFill( IDirect3DSurface9 *pSurface, CONST RECT *pRect, D3DCOLOR color ) {
	onColorFill( pSurface, pRect, color );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->ColorFill( pSurface, pRect, color );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::CreateOffscreenPlainSurface( UINT Width, UINT Height, D3DFORMAT Format,
														   D3DPOOL Pool, IDirect3DSurface9 **ppSurface,
														   HANDLE *pSharedHandle ) {
	onCreateOffscreenPlainSurface( Width, Height, Format, Pool, ppSurface, pSharedHandle );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->CreateOffscreenPlainSurface( Width, Height, Format, Pool,
																				 ppSurface, pSharedHandle );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetRenderTarget( DWORD RenderTargetIndex, IDirect3DSurface9 *pRenderTarget ) {
	onSetRenderTarget( RenderTargetIndex, pRenderTarget );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->SetRenderTarget( RenderTargetIndex, pRenderTarget );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetRenderTarget( DWORD RenderTargetIndex, IDirect3DSurface9 **ppRenderTarget ) {
	onGetRenderTarget( RenderTargetIndex, ppRenderTarget );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->GetRenderTarget( RenderTargetIndex, ppRenderTarget );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetDepthStencilSurface( IDirect3DSurface9 *pNewZStencil ) {
	onSetDepthStencilSurface( pNewZStencil );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetDepthStencilSurface( pNewZStencil );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetDepthStencilSurface( IDirect3DSurface9 **ppZStencilSurface ) {
	onGetDepthStencilSurface( ppZStencilSurface );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->GetDepthStencilSurface( ppZStencilSurface );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::BeginScene() {
	onBeginScene();
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->BeginScene();
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::EndScene() {
	onEndScene();
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->EndScene();
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::Clear( DWORD Count, CONST D3DRECT *pRects, DWORD Flags, D3DCOLOR Color, float Z,
									 DWORD Stencil ) {
	onClear( Count, pRects, Flags, Color, Z, Stencil );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->Clear( Count, pRects, Flags, Color, Z, Stencil );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetTransform( D3DTRANSFORMSTATETYPE State, CONST D3DMATRIX *pMatrix ) {
	onSetTransform( State, pMatrix );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetTransform( State, pMatrix );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetTransform( D3DTRANSFORMSTATETYPE State, D3DMATRIX *pMatrix ) {
	onGetTransform( State, pMatrix );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetTransform( State, pMatrix );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::MultiplyTransform( D3DTRANSFORMSTATETYPE State, CONST D3DMATRIX *pMatrix ) {
	onMultiplyTransform( State, pMatrix );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->MultiplyTransform( State, pMatrix );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetViewport( CONST D3DVIEWPORT9 *pViewport ) {
	onSetViewport( pViewport );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetViewport( pViewport );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetViewport( D3DVIEWPORT9 *pViewport ) {
	onGetViewport( pViewport );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetViewport( pViewport );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetMaterial( CONST D3DMATERIAL9 *pMaterial ) {
	onSetMaterial( pMaterial );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetMaterial( pMaterial );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetMaterial( D3DMATERIAL9 *pMaterial ) {
	onGetMaterial( pMaterial );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetMaterial( pMaterial );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetLight( DWORD Index, CONST D3DLIGHT9 *pLight ) {
	onSetLight( Index, pLight );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetLight( Index, pLight );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetLight( DWORD Index, D3DLIGHT9 *pLight ) {
	onGetLight( Index, pLight );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetLight( Index, pLight );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::LightEnable( DWORD Index, BOOL Enable ) {
	onLightEnable( Index, Enable );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->LightEnable( Index, Enable );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetLightEnable( DWORD Index, BOOL *pEnable ) {
	onGetLightEnable( Index, pEnable );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetLightEnable( Index, pEnable );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetClipPlane( DWORD Index, CONST float *pPlane ) {
	onSetClipPlane( Index, pPlane );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetClipPlane( Index, pPlane );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetClipPlane( DWORD Index, float *pPlane ) {
	onGetClipPlane( Index, pPlane );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetClipPlane( Index, pPlane );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetRenderState( D3DRENDERSTATETYPE State, DWORD Value ) {
	onSetRenderState( State, Value );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetRenderState( State, Value );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetRenderState( D3DRENDERSTATETYPE State, DWORD *pValue ) {
	onGetRenderState( State, pValue );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetRenderState( State, pValue );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::CreateStateBlock( D3DSTATEBLOCKTYPE Type, IDirect3DStateBlock9 **ppSB ) {
	onCreateStateBlock( Type, ppSB );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->CreateStateBlock( Type, ppSB );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::BeginStateBlock() {
	onBeginStateBlock();
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->BeginStateBlock();
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::EndStateBlock( IDirect3DStateBlock9 **ppSB ) {
	onEndStateBlock( ppSB );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->EndStateBlock( ppSB );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetClipStatus( CONST D3DCLIPSTATUS9 *pClipStatus ) {
	onSetClipStatus( pClipStatus );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetClipStatus( pClipStatus );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetClipStatus( D3DCLIPSTATUS9 *pClipStatus ) {
	onGetClipStatus( pClipStatus );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetClipStatus( pClipStatus );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetTexture( DWORD Stage, IDirect3DBaseTexture9 **ppTexture ) {
	onGetTexture( Stage, ppTexture );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetTexture( Stage, ppTexture );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetTexture( DWORD Stage, IDirect3DBaseTexture9 *pTexture ) {
	onSetTexture( Stage, pTexture );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetTexture( Stage, pTexture );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetTextureStageState( DWORD Stage, D3DTEXTURESTAGESTATETYPE Type,
													DWORD *pValue ) {
	onGetTextureStageState( Stage, Type, pValue );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->GetTextureStageState( Stage, Type, pValue );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetTextureStageState( DWORD Stage, D3DTEXTURESTAGESTATETYPE Type,
													DWORD Value ) {
	onSetTextureStageState( Stage, Type, Value );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetTextureStageState( Stage, Type, Value );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetSamplerState( DWORD Sampler, D3DSAMPLERSTATETYPE Type, DWORD *pValue ) {
	onGetSamplerState( Sampler, Type, pValue );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetSamplerState( Sampler, Type, pValue );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetSamplerState( DWORD Sampler, D3DSAMPLERSTATETYPE Type, DWORD Value ) {
	onSetSamplerState( Sampler, Type, Value );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetSamplerState( Sampler, Type, Value );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::ValidateDevice( DWORD *pNumPasses ) {
	onValidateDevice( pNumPasses );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->ValidateDevice( pNumPasses );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetPaletteEntries( UINT PaletteNumber, CONST PALETTEENTRY *pEntries ) {
	onSetPaletteEntries( PaletteNumber, pEntries );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->SetPaletteEntries( PaletteNumber, pEntries );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetPaletteEntries( UINT PaletteNumber, PALETTEENTRY *pEntries ) {
	onGetPaletteEntries( PaletteNumber, pEntries );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->GetPaletteEntries( PaletteNumber, pEntries );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetCurrentTexturePalette( UINT PaletteNumber ) {
	onSetCurrentTexturePalette( PaletteNumber );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetCurrentTexturePalette( PaletteNumber );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetCurrentTexturePalette( UINT *PaletteNumber ) {
	onGetCurrentTexturePalette( PaletteNumber );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetCurrentTexturePalette( PaletteNumber );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetScissorRect( CONST RECT *pRect ) {
	onSetScissorRect( pRect );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetScissorRect( pRect );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetScissorRect( RECT *pRect ) {
	onGetScissorRect( pRect );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetScissorRect( pRect );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetSoftwareVertexProcessing( BOOL bSoftware ) {
	onSetSoftwareVertexProcessing( bSoftware );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetSoftwareVertexProcessing( bSoftware );
	return _hookResult.Hresult;
}

BOOL hookIDirect3DDevice9::GetSoftwareVertexProcessing() {
	onGetSoftwareVertexProcessing();
	if ( !isHooked() ) _hookResult.Bool = origIDirect3DDevice9->GetSoftwareVertexProcessing();
	return _hookResult.Bool;
}

HRESULT hookIDirect3DDevice9::SetNPatchMode( float nSegments ) {
	onSetNPatchMode( nSegments );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetNPatchMode( nSegments );
	return _hookResult.Hresult;
}

float hookIDirect3DDevice9::GetNPatchMode() {
	onGetNPatchMode();
	if ( !isHooked() ) _hookResult.Float = origIDirect3DDevice9->GetNPatchMode();
	return _hookResult.Float;
}

HRESULT hookIDirect3DDevice9::DrawPrimitive( D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex,
											 UINT PrimitiveCount ) {
	onDrawPrimitive( PrimitiveType, StartVertex, PrimitiveCount );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->DrawPrimitive( PrimitiveType, StartVertex, PrimitiveCount );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::DrawIndexedPrimitive( D3DPRIMITIVETYPE PrimitiveType, INT BaseVertexIndex,
													UINT MinVertexIndex, UINT NumVertices, UINT startIndex,
													UINT primCount ) {
	onDrawIndexedPrimitive( PrimitiveType, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex,
							primCount );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->DrawIndexedPrimitive(
			PrimitiveType, BaseVertexIndex, MinVertexIndex, NumVertices, startIndex, primCount );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::DrawPrimitiveUP( D3DPRIMITIVETYPE PrimitiveType, UINT PrimitiveCount,
											   CONST void *pVertexStreamZeroData,
											   UINT VertexStreamZeroStride ) {
	onDrawPrimitiveUP( PrimitiveType, PrimitiveCount, pVertexStreamZeroData, VertexStreamZeroStride );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->DrawPrimitiveUP(
			PrimitiveType, PrimitiveCount, pVertexStreamZeroData, VertexStreamZeroStride );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::DrawIndexedPrimitiveUP( D3DPRIMITIVETYPE PrimitiveType, UINT MinVertexIndex,
													  UINT NumVertices, UINT PrimitiveCount,
													  CONST void *pIndexData, D3DFORMAT IndexDataFormat,
													  CONST void *pVertexStreamZeroData,
													  UINT VertexStreamZeroStride ) {
	onDrawIndexedPrimitiveUP( PrimitiveType, MinVertexIndex, NumVertices, PrimitiveCount, pIndexData,
							  IndexDataFormat, pVertexStreamZeroData, VertexStreamZeroStride );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->DrawIndexedPrimitiveUP(
			PrimitiveType, MinVertexIndex, NumVertices, PrimitiveCount, pIndexData, IndexDataFormat,
			pVertexStreamZeroData, VertexStreamZeroStride );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::ProcessVertices( UINT SrcStartIndex, UINT DestIndex, UINT VertexCount,
											   IDirect3DVertexBuffer9 *pDestBuffer,
											   IDirect3DVertexDeclaration9 *pVertexDecl, DWORD Flags ) {
	onProcessVertices( SrcStartIndex, DestIndex, VertexCount, pDestBuffer, pVertexDecl, Flags );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->ProcessVertices( SrcStartIndex, DestIndex, VertexCount,
																	 pDestBuffer, pVertexDecl, Flags );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::CreateVertexDeclaration( CONST D3DVERTEXELEMENT9 *pVertexElements,
													   IDirect3DVertexDeclaration9 **ppDecl ) {
	onCreateVertexDeclaration( pVertexElements, ppDecl );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->CreateVertexDeclaration( pVertexElements, ppDecl );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetVertexDeclaration( IDirect3DVertexDeclaration9 *pDecl ) {
	onSetVertexDeclaration( pDecl );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetVertexDeclaration( pDecl );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetVertexDeclaration( IDirect3DVertexDeclaration9 **ppDecl ) {
	onGetVertexDeclaration( ppDecl );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetVertexDeclaration( ppDecl );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetFVF( DWORD FVF ) {
	onSetFVF( FVF );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetFVF( FVF );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetFVF( DWORD *pFVF ) {
	onGetFVF( pFVF );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetFVF( pFVF );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::CreateVertexShader( CONST DWORD *pFunction,
												  IDirect3DVertexShader9 **ppShader ) {
	onCreateVertexShader( pFunction, ppShader );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->CreateVertexShader( pFunction, ppShader );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetVertexShader( IDirect3DVertexShader9 *pShader ) {
	onSetVertexShader( pShader );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetVertexShader( pShader );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetVertexShader( IDirect3DVertexShader9 **ppShader ) {
	onGetVertexShader( ppShader );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetVertexShader( ppShader );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetVertexShaderConstantF( UINT StartRegister, CONST float *pConstantData,
														UINT Vector4fCount ) {
	onSetVertexShaderConstantF( StartRegister, pConstantData, Vector4fCount );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->SetVertexShaderConstantF( StartRegister, pConstantData, Vector4fCount );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetVertexShaderConstantF( UINT StartRegister, float *pConstantData,
														UINT Vector4fCount ) {
	onGetVertexShaderConstantF( StartRegister, pConstantData, Vector4fCount );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->GetVertexShaderConstantF( StartRegister, pConstantData, Vector4fCount );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetVertexShaderConstantI( UINT StartRegister, CONST int *pConstantData,
														UINT Vector4iCount ) {
	onSetVertexShaderConstantI( StartRegister, pConstantData, Vector4iCount );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->SetVertexShaderConstantI( StartRegister, pConstantData, Vector4iCount );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetVertexShaderConstantI( UINT StartRegister, int *pConstantData,
														UINT Vector4iCount ) {
	onGetVertexShaderConstantI( StartRegister, pConstantData, Vector4iCount );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->GetVertexShaderConstantI( StartRegister, pConstantData, Vector4iCount );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetVertexShaderConstantB( UINT StartRegister, CONST BOOL *pConstantData,
														UINT BoolCount ) {
	onSetVertexShaderConstantB( StartRegister, pConstantData, BoolCount );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->SetVertexShaderConstantB( StartRegister, pConstantData, BoolCount );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetVertexShaderConstantB( UINT StartRegister, BOOL *pConstantData,
														UINT BoolCount ) {
	onGetVertexShaderConstantB( StartRegister, pConstantData, BoolCount );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->GetVertexShaderConstantB( StartRegister, pConstantData, BoolCount );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetStreamSource( UINT StreamNumber, IDirect3DVertexBuffer9 *pStreamData,
											   UINT OffsetInBytes, UINT Stride ) {
	onSetStreamSource( StreamNumber, pStreamData, OffsetInBytes, Stride );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->SetStreamSource( StreamNumber, pStreamData, OffsetInBytes, Stride );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetStreamSource( UINT StreamNumber, IDirect3DVertexBuffer9 **ppStreamData,
											   UINT *OffsetInBytes, UINT *pStride ) {
	onGetStreamSource( StreamNumber, ppStreamData, OffsetInBytes, pStride );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->GetStreamSource( StreamNumber, ppStreamData, OffsetInBytes, pStride );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetStreamSourceFreq( UINT StreamNumber, UINT Divider ) {
	onSetStreamSourceFreq( StreamNumber, Divider );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->SetStreamSourceFreq( StreamNumber, Divider );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetStreamSourceFreq( UINT StreamNumber, UINT *Divider ) {
	onGetStreamSourceFreq( StreamNumber, Divider );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->GetStreamSourceFreq( StreamNumber, Divider );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetIndices( IDirect3DIndexBuffer9 *pIndexData ) {
	onSetIndices( pIndexData );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetIndices( pIndexData );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetIndices( IDirect3DIndexBuffer9 **ppIndexData ) {
	onGetIndices( ppIndexData );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetIndices( ppIndexData );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::CreatePixelShader( CONST DWORD *pFunction, IDirect3DPixelShader9 **ppShader ) {
	onCreatePixelShader( pFunction, ppShader );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->CreatePixelShader( pFunction, ppShader );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetPixelShader( IDirect3DPixelShader9 *pShader ) {
	onSetPixelShader( pShader );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->SetPixelShader( pShader );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetPixelShader( IDirect3DPixelShader9 **ppShader ) {
	onGetPixelShader( ppShader );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->GetPixelShader( ppShader );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetPixelShaderConstantF( UINT StartRegister, CONST float *pConstantData,
													   UINT Vector4fCount ) {
	onSetPixelShaderConstantF( StartRegister, pConstantData, Vector4fCount );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->SetPixelShaderConstantF( StartRegister, pConstantData, Vector4fCount );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetPixelShaderConstantF( UINT StartRegister, float *pConstantData,
													   UINT Vector4fCount ) {
	onGetPixelShaderConstantF( StartRegister, pConstantData, Vector4fCount );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->GetPixelShaderConstantF( StartRegister, pConstantData, Vector4fCount );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetPixelShaderConstantI( UINT StartRegister, CONST int *pConstantData,
													   UINT Vector4iCount ) {
	onSetPixelShaderConstantI( StartRegister, pConstantData, Vector4iCount );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->SetPixelShaderConstantI( StartRegister, pConstantData, Vector4iCount );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetPixelShaderConstantI( UINT StartRegister, int *pConstantData,
													   UINT Vector4iCount ) {
	onGetPixelShaderConstantI( StartRegister, pConstantData, Vector4iCount );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->GetPixelShaderConstantI( StartRegister, pConstantData, Vector4iCount );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::SetPixelShaderConstantB( UINT StartRegister, CONST BOOL *pConstantData,
													   UINT BoolCount ) {
	onSetPixelShaderConstantB( StartRegister, pConstantData, BoolCount );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->SetPixelShaderConstantB( StartRegister, pConstantData, BoolCount );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::GetPixelShaderConstantB( UINT StartRegister, BOOL *pConstantData,
													   UINT BoolCount ) {
	onGetPixelShaderConstantB( StartRegister, pConstantData, BoolCount );
	if ( !isHooked() )
		_hookResult.Hresult =
			origIDirect3DDevice9->GetPixelShaderConstantB( StartRegister, pConstantData, BoolCount );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::DrawRectPatch( UINT Handle, CONST float *pNumSegs,
											 CONST D3DRECTPATCH_INFO *pRectPatchInfo ) {
	onDrawRectPatch( Handle, pNumSegs, pRectPatchInfo );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->DrawRectPatch( Handle, pNumSegs, pRectPatchInfo );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::DrawTriPatch( UINT Handle, CONST float *pNumSegs,
											CONST D3DTRIPATCH_INFO *pTriPatchInfo ) {
	onDrawTriPatch( Handle, pNumSegs, pTriPatchInfo );
	if ( !isHooked() )
		_hookResult.Hresult = origIDirect3DDevice9->DrawTriPatch( Handle, pNumSegs, pTriPatchInfo );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::DeletePatch( UINT Handle ) {
	onDeletePatch( Handle );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->DeletePatch( Handle );
	return _hookResult.Hresult;
}

HRESULT hookIDirect3DDevice9::CreateQuery( D3DQUERYTYPE Type, IDirect3DQuery9 **ppQuery ) {
	onCreateQuery( Type, ppQuery );
	if ( !isHooked() ) _hookResult.Hresult = origIDirect3DDevice9->CreateQuery( Type, ppQuery );
	return _hookResult.Hresult;
}

void hookIDirect3DDevice9::d3d9_RegisterFont( CD3DFont *pFont ) {
	fontList.push_back( pFont );
	pFont->Initialize( this );
}

void hookIDirect3DDevice9::d3d9_ReleaseFont( CD3DFont *pFont, bool autoDelete ) {
	if ( pFont == nullptr ) return;

	pFont->Invalidate();
	// fontList.removeOne(pFont);
	if ( deque_removeOne( fontList, pFont ) ) {
		if ( autoDelete ) {
			delete pFont;
			pFont = nullptr;
		}
	}
}

void hookIDirect3DDevice9::d3d9_RegisterRender( CD3DRender *pRender ) {
	renderList.push_back( pRender );
	pRender->Initialize( this );
}

void hookIDirect3DDevice9::d3d9_ReleaseRender( CD3DRender *pRender, bool autoDelete ) {
	if ( pRender == nullptr ) return;

	pRender->Invalidate();
	// renderList.removeOne(pRender);
	if ( deque_removeOne( renderList, pRender ) ) {
		if ( autoDelete ) {
			delete pRender;
			pRender = nullptr;
		}
	}
}

void hookIDirect3DDevice9::d3d9_RegisterTexture( SRTexture *pTexture ) {
	textureList.push_back( pTexture );
	pTexture->Initialize( this );
}

void hookIDirect3DDevice9::d3d9_ReleaseTexture( SRTexture *pTexture, bool autoDelete ) {
	if ( pTexture == nullptr ) return;

	// textureList.removeOne(pTexture);
	if ( deque_removeOne( textureList, pTexture ) ) {
		if ( autoDelete ) {
			delete pTexture;
			pTexture = nullptr;
		}
	}
}

void hookIDirect3DDevice9::d3d9_hook( uIDirect3DDevice9 ret ) {
	_hookResult = ret;
	_isHook = true;
}

bool hookIDirect3DDevice9::isHooked() {
	bool ret = _isHook;
	_isHook = false;
	return ret;
}

void hookIDirect3DDevice9::resetHooked() {
	_isHook = false;
}

HRESULT hookIDirect3DDevice9::d3d9_GenerateShader( IDirect3DPixelShader9 **pShader, float alpha, float red,
												   float green, float blue ) {
	char szShader[256];
	ID3DXBuffer *pShaderBuffer = NULL;
	sprintf_s( szShader, sizeof( szShader ), "ps.1.1\ndef c0, %f, %f, %f, %f\nmov r0,c0", red, green, blue,
			   alpha );
	if ( FAILED( D3DXAssembleShader( szShader, sizeof( szShader ), NULL, NULL, 0, &pShaderBuffer, NULL ) ) ) {
		return E_FAIL;
	}

	if ( FAILED( CreatePixelShader( (const DWORD *)pShaderBuffer->GetBufferPointer(), pShader ) ) ) {
		return E_FAIL;
	}

	return S_OK;
}

IDirect3DDevice9 *hookIDirect3DDevice9::d3d9_device() {
	return origIDirect3DDevice9;
}

void hookIDirect3DDevice9::d3d9_hook( HRESULT ret ) {
	_hookResult.Hresult = ret;
	_isHook = true;
}

void hookIDirect3DDevice9::d3d9_hook( ULONG ret ) {
	_hookResult.Ulong = ret;
	_isHook = true;
}

void hookIDirect3DDevice9::d3d9_hook( UINT ret ) {
	_hookResult.Uint = ret;
	_isHook = true;
}

void hookIDirect3DDevice9::d3d9_hook( BOOL ret ) {
	_hookResult.Bool = ret;
	_isHook = true;
}

void hookIDirect3DDevice9::d3d9_hook( float ret ) {
	_hookResult.Float = ret;
	_isHook = true;
}

CD3DFont *hookIDirect3DDevice9::d3d9_CreateFont( const char *szFontName, int fontHeight,
												 DWORD dwCreateFlags ) {
	CD3DFont *pFont = new CD3DFont( szFontName, fontHeight, dwCreateFlags );
	d3d9_RegisterFont( pFont );
	return pFont;
}

CD3DRender *hookIDirect3DDevice9::d3d9_CreateRender( int numVertices ) {
	CD3DRender *pRender = new CD3DRender( numVertices );
	d3d9_RegisterRender( pRender );
	return pRender;
}

SRTexture *hookIDirect3DDevice9::d3d9_CreateTexture( int width, int height ) {
	SRTexture *pTexture = new SRTexture( width, height );
	d3d9_RegisterTexture( pTexture );
	return pTexture;
}
