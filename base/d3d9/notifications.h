#ifndef NOTIFICATIONS_H
#define NOTIFICATIONS_H

#include "proxydirectx.h"
#include "color.h"

/**
 * @brief Класс для вывода уведомлений на экран
 */
class SRNotifications {
public:
	/**
	 * @brief Конструктор
	 * @param parent Родительский класс. Если не указан, то необходимо явно удалять объект
	 * @param font Класс шрифта. Если не указан, то будет создан Tahoma с размером 9
	 */
	SRNotifications( class CD3DFont *font = nullptr );
	virtual ~SRNotifications();

	/**
	 * @brief Добавление текста в очередь на вывод
	 * @param text Текст который будет выведен
	 * @param additionalTime Дополнительное время показа в миллисекундах
	 */
	virtual void addText( std::string_view text, int additionalTime = 0 );

	/**
	 * @brief Устанавливает позицию для вывода уведомлений
	 * @param pos Позиция в пикселях
	 */
	virtual void setPosition(POINT pos);
	/**
	 * @brief Возвращает позицию для вывода уведомлений
	 * @return Позиция в пикселях
	 */
	virtual POINT position();

	/**
	 * @brief Устанавливает лимит уведомлений
	 * @param limit Максимальное количество уведомлений
	 */
	virtual void setLimit(int limit);
	/**
	 * @brief Возвращает лимит уведомлений
	 * @return Максимальное количество уведомлений
	 */
	virtual int limit();

	/**
	 * @brief Устанавливает цвето, которым будут рисоваться уведомления
	 * @param color Цвет уведомлений
	 */
	virtual void setColor(SRColor color);
	/**
	 * @brief Возвращает цвет, которым рисуются уведомления
	 * @return Цвет уведомлений
	 */
	virtual SRColor color();

	/**
	 * @brief Устанавливает время, которое нужно на прочтение одного символа уведомления
	 * @param time Время чтения одного символа в миллисекундах
	 */
	virtual void setReadTime(int time);
	/**
	 * @brief Возвращает время, которое нужно на прочтение одного символа уведомления
	 * @return Время чтения одного символа в миллисекундах
	 */
	virtual int readTime();

	/**
	 * @brief Устанавливает время, которое требуется, что бы заметить новое уведомление
	 * @param time Время реакции на уведомление в миллисекундах
	 */
	virtual void setReactionTime(int time);
	/**
	 * @brief Возвращает время, которое требуется, что бы заметить новое уведомление
	 * @return Время реакции на уведомление в миллисекундах
	 */
	virtual int reactionTime();

private:
	/// Очередь текста для вывода на экран
	std::deque<std::pair<std::string, int>> _queue;
	/// Позиция текста на экране в пикселях
	POINT _pos;
	/// Максимальное количество уведомлений
	int _limit;
	/// Цвет уведомлений
	SRColor _color;
	/// Время, которое требуется на прочтение одного символа
	int _readTime;
	/// Время, которое требуется, что бы заметить уведомление
	int _reactionTime;
	/// Шрифт, которым рисуются увендомления
	class CD3DFont *_font;
	/// Внутренняя переменная, определяющая был ли создан шрифт в данном классе
	bool _fontIsCreated;

	/**
	 * @brief Слот с обработкой очереди
	 * @details Регистрируется и удаляется сам
	 */
	void Present();

	size_t _present;
};

#endif // NOTIFICATIONS_H
