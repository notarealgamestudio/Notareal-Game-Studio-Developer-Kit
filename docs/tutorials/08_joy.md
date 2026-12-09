# 8. Talking to Joy

Joy is the studio's built-in assistant: the box at the bottom of the studio. In the browser page she runs in **keyword mode** (the bar says so): she understands a limited set of sentences. The full model is in the desktop program.

Sentences that worked when tried in the studio: "check my game" (reports the project), "make a kart racing game with 3 rivals and 5 laps" (builds a new game and asks you to confirm "Use it"). Sentences that did NOT work in keyword mode: "make the jump higher" and, on a platformer, "make the scouts tougher". When she does not understand she says so and lists examples.

She keeps project memory, can only use the tools her role allows, and logs every tool call. The ask-first switch ("Ask me before Joy removes or replaces work...", in Game settings) exists and is off by default so she is never slowed down.

When something goes wrong while building, the fix goes into her knowledge as an `F()` entry (`ds/kit/nrknowledge.js`) so she can use it next time.
