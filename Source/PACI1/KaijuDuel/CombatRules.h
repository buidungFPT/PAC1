#pragma once

// Prototype balancing only; these numbers are not claims about the film.
struct FDuelVitals
{
    float MaxHealth;
    float Health;
    double NextAttackTime = 0.;

    explicit FDuelVitals(float InMaxHealth = 250.f) : MaxHealth(InMaxHealth), Health(InMaxHealth) {}
    bool IsAlive() const { return Health > 0.f; }
    void Damage(float Amount) { if (Amount > 0.f) Health = Amount >= Health ? 0.f : Health - Amount; }
    bool TryAttack(double Now, double Cooldown)
    {
        if (!IsAlive() || Now < NextAttackTime) return false;
        NextAttackTime = Now + Cooldown;
        return true;
    }
    void Reset() { Health = MaxHealth; NextAttackTime = 0.; }
};

enum class EDuelResult { Fighting, Victory, Defeat };
inline EDuelResult GetDuelResult(const FDuelVitals& Player, const FDuelVitals& Enemy)
{
    if (!Player.IsAlive()) return EDuelResult::Defeat;
    return Enemy.IsAlive() ? EDuelResult::Fighting : EDuelResult::Victory;
}
inline bool CanMeleeHit(float Distance, float ForwardDot, float Range)
{
    return Distance <= Range && ForwardDot >= .45f;
}
