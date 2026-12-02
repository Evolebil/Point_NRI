#include "engine.h"
#include <iostream>

int main(int argc, char** argv) {
    const int first = argc > 1 ? std::stoi(argv[1]) : 0;
    const bool trained = argc > 2;
    const int n = argc > 3 ? std::stoi(argv[3]) : 600;
    if (first < 0 || n < 2) return 1;
    pn::PNet policy;
    if (trained && !pn::loadP(argv[2],policy,true)) return 1;
    const int modes = trained ? 3 : 2;
    const char* names[] = {"без связи","правило","сеть"};
    const auto prices = trainingPrices();
    RequestStats total[3];
    double scores[3] = {}, sum[3] = {}, squares[3] = {};
    int draws[3] = {};
    long long illegal[3] = {};
    for (int seed = first; seed < first + n; ++seed) {
        rng.seed(912000 + seed);
        Boss b[4];
        const long long budget = 200LL << (seed % 6);
        makePair(budget,prices,b[0],b[1]);
        makePair(budget,prices,b[2],b[3]);
        std::vector<RosterEntry> roster{{&b[0],0},{&b[1],1},{&b[2],0},{&b[3],1}};
        double paired[3] = {};
        for (int side = 0; side < 2; ++side) {
            for (int mode = 0; mode < modes; ++mode) {
                rng.seed(818000 + seed);
                pn::Ctx ctx;
                if (trained) {
                    ctx.net = &policy;
                    ctx.greedy = true;
                    ctx.rng.seed(418000 + seed);
                    ctx.seats.resize(4);
                    for (int i = 0; i < 4; ++i) ctx.seats[i].active = roster[i].team == side;
                    pn::g_pctx = &ctx;
                }
                RequestStats stats;
                unsigned teams = mode == 0 ? 0u : (1u << side);
                const int result = fightRoster(roster,nullptr,nullptr,nullptr,nullptr,teams,&stats,mode == 2);
                pn::g_pctx = nullptr;
                illegal[mode] += ctx.illegal;
                double score = result < 0 ? 0.5 : result == side;
                scores[mode] += score;
                paired[mode] += score / 2;
                draws[mode] += result < 0;
                for (int k = 1; k <= 4; ++k) {
                    total[mode].sent[k] += stats.sent[k];
                    total[mode].answered[k] += stats.answered[k];
                }
            }
        }
        for (int mode = 1; mode < modes; ++mode) {
            double diff = paired[mode] - paired[0];
            sum[mode] += diff;
            squares[mode] += diff * diff;
        }
    }
    for (int mode = 0; mode < modes; ++mode) {
        double halfCI = 1.96 * std::sqrt((squares[mode]-sum[mode]*sum[mode]/n)/(n*(n-1.0)));
        std::cout << names[mode] << " fights " << 2*n << " score " << scores[mode]/(2*n)
                  << " draws " << draws[mode] << " illegal " << illegal[mode]
                  << " delta " << sum[mode]/n << " halfCI " << halfCI << "\n";
        for (int k = 1; k <= 4; ++k)
            std::cout << k << " " << total[mode].sent[k] << " " << total[mode].answered[k] << "\n";
    }
}
