# Visual audit — 2026-12-09

Status: BLOCKED before game viewport creation. No C++ changes, no commit.

- Read codex-handoff.md and JaegerVisualAudit.cpp.
- Ran `flock Saved/ue-tool.lock Scripts/play.sh -ExecCmds="JaegerVisualAudit" -nosound`; initially waited for the existing lock. After it was released, Unreal crashed (139) in FCurlMultiPollEventLoopHttpThread: `Wakeup is unavailable or failed`.
- Verified installed engine source CurlHttpManager.cpp supports `-useeventloop=false`; retried with that argument. Exit 1, `Could not initialize SDL: No available video device`, despite DISPLAY=:1 and /tmp/.X11-unix/X1 existing.
- Logs: /tmp/jaeger-visual-audit.log and /tmp/jaeger-visual-audit-retry.log.
- /home/hiepcao/pacific/PACI1/Saved/Verification/Mechs/: 0 PNG. No audit-complete result, mismatches unmeasured, images not reviewed, no contact sheets.
- No C++ changed; build and the 15 automation tests were not rerun.

Next: run from a desktop terminal with GPU/display access, without interacting with the game:

```bash
cd /home/hiepcao/pacific/PACI1
flock Saved/ue-tool.lock Scripts/play.sh -ExecCmds="JaegerVisualAudit" -nosound -useeventloop=false > /tmp/jaeger-visual-audit-desktop.log 2>&1
```

Then require `AUDIT_COMPLETE models=6 captures=40 mismatches=0`, verify exactly 40 fresh images, generate contact sheets and inspect every image. Follow original handoff for hardening and mandatory build + 15 tests if C++ is changed. Do not commit.

## Later continuation

The environment was opened up and the user requested removing the old visible locomotion. The final GPU offscreen audit now completes with models=6 captures=40 mismatches=0; final build and 16/16 automation pass. See /home/hiepcao/pacific/PACI1/docs/locomotion-clips/clip-only-result.md for changes, reviewed images and real-window limitation. The earlier blocked status above describes only the first attempt.
