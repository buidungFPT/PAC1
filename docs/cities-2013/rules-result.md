# Final mission rules result

Implemented only Source/PACI1/Campaign/CampaignRules.h and Tests/campaign_rules_test.cpp, plus this result file. Header has no Unreal dependencies.

## Integration interface

Namespace Campaign2013; enums Stage and Event exactly as handoff. Instantiate `Campaign2013::State`. Public read fields: stage, failed, hasKaijuSignature, makoSafe, reactorArmed. Mutate via `bool Apply(Event)`, `void Fail()`, `void Retry()`, and `bool Restore(Stage)`.

Apply returns false for out-of-order, duplicate, unknown or failed-state events without mutation. Restore rejects unknown Stage values without mutation. Root persistence should store the stage integer, cast to Stage and call Restore; check its bool return. Restore clears failure and reconstructs canonical prerequisite flags. Retry only acts when failed and restores the last stage entry; BiologicalGate loses an acquired signature on retry, Anteverse retains the signature but repeats Mako ejection, Escape retains signature/Mako/reactor prerequisites. Retry while healthy preserves partial progress. Completed checkpoint remains Complete after failure/retry.

## Verification

Test written before implementation. Initial compile established missing header. With minimal API stub, test compiled and failed on first valid Arrive transition (line 13). Implemented rules; then executed:

`c++ -std=c++17 -Wall -Wextra -Werror -pedantic Tests/campaign_rules_test.cpp -o /tmp/campaign_rules_test && /tmp/campaign_rules_test`

Result: exit 0, `Campaign rules: all checks passed`. Covers complete Breach -> Anteverse -> escape, invalid ordering, gate signature, duplicate events, failure blocking all events, repeated failure, retry checkpoints, all eight valid Restore checkpoints and invalid positive/negative enum values. No Unreal build or gameplay verification performed by rules agent; parent owns integration checks. No commit/push.

## Limits

Stage persistence intentionally saves checkpoint progress rather than partial actions inside a stage. Public fields are exposed per contract; callers must use methods for state mutation to preserve invariants. State machine does not model combat health or timers, owned by runtime.
