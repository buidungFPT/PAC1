#include "../Source/PACI1/KaijuDuel/CombatRules.h"
#include <cassert>
#include <iostream>
int main()
{
    FDuelVitals player(250.f), enemy(300.f);
    assert(player.TryAttack(0., .65));
    assert(!player.TryAttack(.1, .65));
    assert(player.TryAttack(.65, .65));
    enemy.Damage(28.f);
    assert(enemy.Health == 272.f);
    enemy.Damage(-100.f);
    assert(enemy.Health == 272.f);
    assert(CanMeleeHit(200.f, .8f, 240.f));
    assert(!CanMeleeHit(241.f, 1.f, 240.f));
    assert(!CanMeleeHit(150.f, -.1f, 240.f));
    enemy.Damage(10000.f);
    assert(enemy.Health == 0.f);
    assert(!enemy.TryAttack(100., .65));
    assert(GetDuelResult(player, enemy) == EDuelResult::Victory);
    player.Damage(250.f);
    assert(GetDuelResult(player, enemy) == EDuelResult::Defeat);
    player.Reset(); enemy.Reset();
    assert(player.Health == 250.f && enemy.Health == 300.f);
    assert(player.TryAttack(0., .65));
    assert(GetDuelResult(player, enemy) == EDuelResult::Fighting);
    std::cout << "PASS: health, cooldown, range/facing, defeat/victory and reset\n";
}
