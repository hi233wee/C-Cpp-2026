#pragma once

#include "../common/type.hpp"
#include "../common/console.hpp"
#include "../common/tools.hpp"

#include <algorithm>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include <windows.h>


namespace _zoo_
{

inline const std::string A = R"(animal\)";
inline const std::string E = R"(.mav)";

// 要加动物就构造一个 //
class animal
{
public:
    const std::string name_, sound_;

    animal(const std::string &name, const std::string &sound) noexcept : name_(name), sound_(sound) {}

    ~animal() = default;

    animal(const animal &a) noexcept : name_(a.name_), sound_(a.sound_) {}

    animal(animal&&) = delete;
    animal& operator=(const animal&) = delete;
    animal& operator=(animal&&) = delete;

    void call() const
    {
        PlaySoundA((A + name_ + E).c_str(), NULL, SND_FILENAME | SND_NODEFAULT);

        // 文件格式自己看, 不一样或没有就不放 //

        const i32 y = _con_::cursor_row();
        _con_::put_line(0, y, 7, to_wide(sound_));
        _con_::gotoxy(0, y + 1);
    }
};


// 装动物的动物园 //
class zoo
{
private:
    std::vector<animal*> p_;

public:
    zoo(){}
    zoo(const zoo&) = delete;
    zoo(zoo&&) = delete;
    zoo& operator=(const zoo&) = delete;
    zoo& operator=(zoo&&) = delete;

    ~zoo()
    {
        for (ui64 i = 0; i < p_.size(); ++i) { delete p_[i]; }
        p_.clear();
    }

    void add(const animal &a)
    {
        p_.push_back(new animal(a));
    }


    void remove(ci64 pos)
    {
        if (pos < 0 || cast_<ui64>(pos) >= p_.size()) { return; }   // 懒得写 error
        delete p_[pos];
        p_.erase(p_.begin() + pos);
    }


    void sort()
    {
        std::sort(p_.begin(), p_.end(), [](const animal *a, const animal *b) { return a->name_ < b->name_; });
    }


    void shuffle()
    {
        std::random_device RD;
        std::mt19937 gen(RD());

        for (ui64 i = 0; i < p_.size(); ++i)
        {
            std::uniform_int_distribution<ui64> dist(i, p_.size() - 1);
            std::swap(p_[i], p_[dist(gen)]);
        }
    }


    void call() const noexcept
    {
        for (auto a : p_) { a->call(); }
    }


    void call(ci64 pos) const noexcept
    {
        if (pos < 0 || cast_<ui64>(pos) >= p_.size()) { return; }   // 懒得写 error
        p_[pos]->call();
    }
};

}   // namespace _zoo_
