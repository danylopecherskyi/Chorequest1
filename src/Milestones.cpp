#include "Milestones.h"

namespace Milestones {

const std::vector<MilestoneReward>& all() {
    static const std::vector<MilestoneReward> list = {
        // кожні 5 рівнів: 20..50
        {20, 150,   {"title_rising"},                          false, false},
        {25, 200,   {"frame_orange"},                          false, false},
        {30, 300,   {"title_master"},                          false, false},
        {35, 400,   {"flame_blue"},                            false, false},
        {40, 500,   {"theme_aurora"},                          false, false},
        {45, 600,   {"frame_platinum"},                        false, false},
        {50, 1000,  {"title_champion", "flame_purple"},        false, false},
        // великі віхи кожні 10 рівнів: 60..100
        {60, 1500,  {"theme_galaxy", "title_commander"},       true,  false},
        {70, 2000,  {"flame_rainbow"},                         true,  false},
        {80, 3000,  {"frame_royal", "title_grandmaster"},      true,  false},
        {90, 4000,  {"theme_royal", "title_legend"},           true,  false},
        // рівень 100: ексклюзивний титул, особлива тема, королівський ефект і досягнення
        {100, 10000, {"title_cqlegend", "theme_legend", "flame_royal"}, true, true},
    };
    return list;
}

const MilestoneReward* forLevel(int level) {
    for (const auto& m : all())
        if (m.level == level) return &m;
    return nullptr;
}

} // namespace Milestones
