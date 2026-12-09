# 2. Rules without code (Logic)

A rule is: WHEN something happens, IF a test is true, DO actions, ELSE do other actions.

1. Open **Timeline**, then the **Logic** tab, and press **+ New rule**.
2. WHEN: pick the trigger (the default is "When the level starts").
3. IF: add a condition if you want one (for example "A number compares").
4. DO: pick an action such as **Add to the score** and type an amount. Walked in the studio: choosing it and typing 50 stores `add_score 50`.
5. Under **Try the rules**, press **Level starts**: the log shows `level_start -> +50 score`. That preview runs in the studio.
6. The editor says in plain words if the engine you picked cannot run an action. Fix that before exporting.

Where the rules run in a ROM: the Somari Maker DS engine reads the `LOGC` block (`ds/kit/nrlogic.js`, `ds/engine/common/nrlogic.h`). Other engines do not run rules yet, so for them the rules are only the preview. Tests: `ds/tests/test_logic*.js`.
