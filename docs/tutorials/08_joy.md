# 8. Talking to Joy

Joy is the studio's built-in assistant. Ask her in plain words ("make the jump higher", "check this level", "what does this error mean"). She keeps project memory, can only use the tools her role allows, and logs every tool call. An ask-first switch exists but is off by default so she is never slowed down.

When something goes wrong while building, the fix goes into her knowledge as an `F()` entry (`ds/kit/nrknowledge.js`) so she can use it next time.
