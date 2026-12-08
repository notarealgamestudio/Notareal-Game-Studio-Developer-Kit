# 2. Rules without code (Logic)

A rule is: WHEN something happens, IF a test is true, DO actions, ELSE do other actions.

1. Open the **Logic** tab and press **+ New rule**.
2. Pick the trigger (for example level start).
3. Add a condition if you want one (for example score over 100).
4. In DO choose an action, such as **Add to the score**, and type a number.
5. The editor tells you in plain words if the engine you picked cannot run an action. Fix that before exporting.

Under the hood the rules compile to a small `LOGC` block that the DS engine reads (`ds/kit/nrlogic.js`, `ds/docs` ADR 0003). Tests: `ds/tests/test_logic*.js`.
