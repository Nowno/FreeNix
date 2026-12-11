//
// Created by Nono on 11/12/2026.
//

#ifndef FREENIX_LOADER_HPP
#define FREENIX_LOADER_HPP
#include <string_view>

class Loader
{
    public:
    static bool Inject(uint32_t pid, std::wstring_view dll_path);


    private:
    static constexpr uint32_t PROCESS_ACCESS_MASK = 0x0008 | 0x0010 | 0x0020 | 0x0002 | 0x0400;
                                                //  VM OP  |  Read  |  Write | Thread | Query
};


#endif //FREENIX_LOADER_HPP
