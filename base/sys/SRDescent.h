#ifndef SRDESCENT_H
#define SRDESCENT_H

#include <deque>

template<typename T> inline bool deque_removeOne( std::deque<T> &deq, T v ) {
	for(int i = 0; i < deq.size(); ++i){
		if (deq.at(i) == v){
			deq.erase(deq.begin() + i);
			return true;
		}
	}
	return false;
}

/// Класс позволяет указать родительский класс, что бы автоматически удалять дочерние классы.
class SRDescent
{
public:
	/// \param[in] parent Родитель этого класса
	SRDescent(SRDescent *parent = nullptr);
	virtual ~SRDescent();

	/// \return Указатель на родителя.
	virtual const SRDescent *parent();
	/**
	 * \brief Установление родителя (смена родителя)
	 * \param[in] parent родитель
	 */
	virtual void setParent(SRDescent *parent);

protected:
	/**
	 * \brief Добавление дочернего класса
	 * \param[in] chield дочерний класс
	 */
	virtual void addChield(SRDescent *chield);
	/**
	 * \brief Удаление дочернего класса из списка дочерних классов
	 * \param[in] chield дочерний класс
	 * \return \b biil -> успешность выполнения
	 */
	virtual bool removeChield(SRDescent *chield);

private:
	SRDescent *_parent = nullptr;
	std::deque<SRDescent*> _chields;
};

#endif // SRDESCENT_H
