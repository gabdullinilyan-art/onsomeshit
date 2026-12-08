#ifndef CCREATETEXTURE_H
#define CCREATETEXTURE_H

#include "d3drender.h"
#include "color.h"
#include <SRSignal.hpp>

/**
 * \brief Класс реализующий рисование на текстуре
 */
class SRTexture
{
	friend class hookIDirect3DDevice9;

public:
	/**
	 * \brief Конструктор
	 * \param width ширина текстуры
	 * \param height высота текстуры
	 * \param parent родительский класс
	 */
	SRTexture(int width, int height);
	virtual ~SRTexture();

	/**
	 * \brief Начало рисования в текстуру
	 */
	virtual void Begin();
	/**
	 * \brief Завершение рисования в текстуру
	 */
	virtual void End();

	/**
	 * \brief Удаление всего с текстуры
	 * \param color цвет, которым будет залита текстура после очистки
	 * \return успешность выполнения
	 */
	virtual bool Clear();
	/**
	 * \brief Рисование текстуры на экране
	 * \param X позиция
	 * \param Y позиция
	 * \param W ширина
	 * \param H высота
	 * \return успешность выполнения
	 */
	virtual bool Render( int X, int Y, int W = 0, int H = 0 );
	/**
	 * \brief Сохранение текстуры в файл
	 * \param fileName название файла
	 * \return HRESULT
	 */
	virtual HRESULT Save( std::string_view fileName );
	/**
	 * \brief Сохранение текстуры в память
	 * \param buffer буффер для текстуры в памяти
	 * \return HRESULT
	 */
	virtual HRESULT Save( class ID3DXBuffer *buffer );

	/**
	 * \brief вращение текстуры по оси X
	 * \detail поворачивает текстуру вправо
	 * \param rx псевдоугол вращения
	 */
	virtual void setRotX(float rx);
	/**
	 * \brief вращение текстуры по оси Y
	 * \detail поворачивает текстуру вверх (и превращает ее в говно)
	 * \param ry псевдоугол вращения
	 */
	virtual void setRotY(float ry); // хуйня
	/**
	 * \brief вращение текстуры по оси Z
	 * \detail поворачивает текстуру по часовой стрелке, беря за точку опоры левый верхний угол
	 * \param rz псевдоугол вращения
	 */
	virtual void setRotZ(float rz);

	/**
	 * \brief вращение текстуры по оси X
	 * \return псевдоугол
	 */
	virtual float rotX();
	/**
	 * \brief вращение текстуры по оси Y
	 * \return псевдоугол
	 */
	virtual float rotY();
	/**
	 * \brief вращение текстуры по оси Z
	 * \return псевдоугол
	 */
	virtual float rotZ();

	/**
	 * \brief реинициализация текстуры
	 * \param width новая ширина текстуры
	 * \param height новая высота текстуры
	 */
	virtual void ReInit( int width, int height );

	/// \return указатель на текстуру
	virtual IDirect3DTexture9* GetTexture();
	/// \return размер текстуры
	virtual POINT GetSize();

	SRSignal<>onReleased;
	SRSignal<>onInitialized;

protected:
	virtual void Release();
	virtual void Initialize( IDirect3DDevice9 *pDevice = nullptr );
	virtual bool Draw(IDirect3DTexture9 *texture, int X, int Y, int W = 0, int H = 0);

	IDirect3DTexture9*		pTexture;
	POINT					textureSize;
	IDirect3DDevice9*		pDevice;

	float					_rx, _ry, _rz;

	bool					isRenderToTexture;
	bool					isReleased;
	bool                    kIsCalledFirstInitialize;

private:
	LPDIRECT3DSURFACE9      PP1S;
	LPDIRECT3DSURFACE9      DS;
	LPDIRECT3DSURFACE9		OldRT, OldDS;

	CD3DRender              *render;
};

#endif // CCREATETEXTURE_H
