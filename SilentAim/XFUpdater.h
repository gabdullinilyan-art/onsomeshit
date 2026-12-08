#ifndef XFUpdater_H
#define XFUpdater_H

#include <cstdint>
#include <string>
#include <thread>
#include <atomic>

enum class eXFUpdater{
	not_updated,
	updated,
	checking
};

/**
 * @brief Данный класс позволяет чекать обновы тем
 * @details Сама проверка происходит в отдельном потоке, так что soft-локов нет. Для работы класс использует WinAPI.
 */
class XFUpdater{
public:
	/**
	 * @brief Конструктор класса
	 * @param url ссылка на форум
	 * @param threadId id темы
	 * @param lastUpdate время последнего обновления
	 * @param time_offset разница во времени, при привышении которой тема считается обновленной
	 * @details По умолчанию тема считается обновленной по истечению ровно 1 часа.
	 */
	XFUpdater( const std::string_view &url, size_t threadId, size_t lastUpdate = 0, size_t timeOffset = 3600 );
	virtual ~XFUpdater();

	/**
	 * @brief Изменяет URL форума
	 * @param url новый url
	 * @details Вызывает блокирующую операцию!
	 */
	void changeUrl( const std::string_view &url );
	/**
	 * @brief Изменяет id темы
	 * @param threadId новый id
	 * @param lastUpdate время последнего обновления темы
	 * @details Вызывает блокирующую операцию!
	 */
	void changeThreadId( size_t threadId, size_t lastUpdate = 0 );
	/**
	 * @brief Изменяет временной оффсет, по истечению которого темма считается обновленной
	 * @param time_offset новый временной оффсет
	 * @details Вызывает блокирующую операцию!
	 */
	void changeTimeOffset( size_t timeOffset = 3600 );
	/**
	 * @brief Результат проверки
	 * @return eXFUpdater::updated, если тема была обновлена
	 */
	eXFUpdater result();
	/**
	 * @brief Инициализирует проверку обновлений
	 * @details Вызывает блокирующую операцию!
	 */
	void tryCheck();

protected:
	std::string_view _url;
	size_t _threadId;
	size_t _lastUpdate;
	size_t _timeOffset;
	std::atomic<eXFUpdater> _result;
	std::thread *_thread;

	/**
	 * @brief Убийство потока обновления
	 * @details Блокирующая операция!
	 */
	void killThread();
};

#endif XFUpdater_H
