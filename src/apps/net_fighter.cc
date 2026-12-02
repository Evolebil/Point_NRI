// ============================================================================
// Сеть-боец v21 (src/ai/prim_net.h): ходит примитивами и видит карту; обучение — копирование бота, затем PPO (prim_train.h).
//
//   ./net_fighter pinit <файл> [зерно]                           — случайные начальные веса
//   ./net_fighter psmoke <файл> [боёв]                           — бои сети против бота: решения и отказы исполнителя (должно быть 0)
//   ./net_fighter check                                          — повтор записанных примитивов бота даёт тот же бой до бита
//   ./net_fighter pconv <из.bin> <в.bin>                         — сохранить веса старого формата в нынешнем (перенос признаков)
//   ./net_fighter pbc <боёв> <проходов> <зерно> <веса.bin> [старт] — копирование бота
//   ./net_fighter ptrain <итераций> <боёв> <зерно> <веса.bin> [старт] — PPO, продолжает с <веса>.state
//   ./net_fighter ptrain2 ... / peval2 ... — те же аргументы, бой 2×2; для обучения отдельный выходной файл
//   ./net_fighter peval <веса.bin> <боёв>                        — сеть против бота на отложенных боях
//   ./net_fighter preplay <веса.bin> <бюджет> <зерно> <файл.html> — бой сети в просмотрщик: шаги сети, её туман войны
//   ./net_fighter pfair <веса.bin> <пар>                         — честная проверка: та же пара боссов, сеть за каждого из двух, ИНТ 16 у обоих
// Сборка: make (программа — build/net_fighter)
// ============================================================================
#include "engine.h"
#include <cstdio>
#include "prim_train.h"

int main(int argc, char** argv) {
    const std::string cmd = argc > 1 ? argv[1] : "";
    if (cmd == "pinit") return pt::pinitMain(argc, argv);
    if (cmd == "psmoke") return pt::psmokeMain(argc, argv);
    if (cmd == "check") return pt::checkMain();
    if (cmd == "pconv") {
        pn::PNet n;
        if (argc < 4 || !pn::loadP(argv[2], n, true) || !pn::saveP(argv[3], n)) return 1;
        std::printf("веса записаны в нынешнем формате: %s\n", argv[3]);
        return 0;
    }
    if (cmd == "pbc" || cmd == "pbc2") return pt::bcMain(argc, argv, cmd == "pbc2");
    if (cmd == "ptrain2") return pt::trainMain(argc, argv, true);
    if (cmd == "peval2") return pt::evalMain(argc, argv, true);
    if (cmd == "ptrain") return pt::trainMain(argc, argv);
    if (cmd == "peval") return pt::evalMain(argc, argv);
    if (cmd == "preplay") return pt::replayMain(argc, argv);
    if (cmd == "pfair") return pt::fairMain(argc, argv);
    std::fprintf(stderr, "использование: net_fighter pinit|psmoke|check|pconv|pbc|pbc2|ptrain|ptrain2|peval|peval2|preplay|pfair (см. шапку файла)\n");
    return 1;
}
