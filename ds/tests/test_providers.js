/* WP-4.5: model providers behind one interface; core editing works with no network and no model. */
const AI = require('../kit/nrai.js'), base = require('../examples/lakewood_run.json');
let ok = 0, bad = 0; const t = (n, c, i) => { console.log((c ? 'PASS ' : 'FAIL ') + n + (c || i === undefined ? '' : ' ' + i)); c ? ok++ : bad++; };
(async () => {
    const calls = []; const fakeFetch = (reply, status) => async (u, o) => { calls.push({ u, o }); return { ok: (status || 200) < 400, status: status || 200, json: async () => reply }; };
    t('providers: none, llama, ollama, openai, anthropic', ['none', 'llama', 'ollama', 'openai', 'anthropic'].every(k => AI.providers[k]) && AI.providerList().length === 5);
    t('local providers are marked local, cloud ones network', AI.providers.llama.local && AI.providers.ollama.local && !AI.providers.openai.local && AI.providers.anthropic.network);
    let r = AI.provider({}); t('no config gives no model and no note of failure', r.llm === null && r.provider === 'none');
    r = AI.provider({ provider: 'none' }); t('provider none gives null', r.llm === null);
    r = AI.provider({ provider: 'bogus' }); t('unknown provider falls back to keywords with a plain note', r.llm === null && /Unknown/.test(r.note));
    r = AI.provider({ provider: 'llama', url: 'http://127.0.0.1:8080' }, fakeFetch({ choices: [{ message: { content: '{"a":1}' } }] })); t('llama builds a model', typeof r.llm === 'function');
    t('llama answers through the interface', (await r.llm('hi')) === '{"a":1}' && /127\.0\.0\.1/.test(calls.at(-1).u));
    r = AI.provider({ provider: 'ollama' }, fakeFetch({ message: { content: 'yo' } })); t('ollama answers through the interface', (await r.llm('hi')) === 'yo');
    r = AI.provider({ provider: 'llama', url: 'http://example.com:8080' }); t('a local provider refuses a non-local address and falls back', r.llm === null && /this computer/.test(r.note));
    const n0 = calls.length;
    r = AI.provider({ provider: 'openai', apiKey: 'sk-secret' }, fakeFetch({})); t('cloud is off without the opt-in switch', r.llm === null && /off until/.test(r.note));
    r = AI.provider({ provider: 'openai', cloud: true }, fakeFetch({})); t('cloud is off without a key', r.llm === null);
    t('no request was made while cloud was off', calls.length === n0);
    r = AI.provider({ provider: 'openai', cloud: true, apiKey: 'sk-secret' }, fakeFetch({ choices: [{ message: { content: 'cloud' } }] })); t('openai opt-in answers', (await r.llm('hi')) === 'cloud');
    const last = calls.at(-1); t('key only in the header, https address, never in the prompt body', /^https:\/\/api\.openai\.com/.test(last.u) && last.o.headers.authorization === 'Bearer sk-secret' && !last.o.body.includes('sk-secret'));
    r = AI.provider({ provider: 'anthropic', cloud: true, apiKey: 'sk-ant-x' }, fakeFetch({ content: [{ text: 'hello' }] })); t('anthropic opt-in answers', (await r.llm('hi')) === 'hello' && calls.at(-1).o.headers['x-api-key'] === 'sk-ant-x');
    r = AI.provider({ provider: 'openai', cloud: true, apiKey: 'k', url: 'http://insecure.example' }); t('a cloud address must be https', r.llm === null && /https/.test(r.note));
    r = AI.provider({ provider: 'openai', cloud: true, apiKey: 'sk-leak' }, fakeFetch({}, 401)); let msg = ''; try { await AI.safeLlm(r.llm, { apiKey: 'sk-leak' })('hi'); } catch (e) { msg = e.message; } t('an API error is plain and never shows the key', /error \(401\)/.test(msg) && !msg.includes('sk-leak'), msg);
    const boom = async () => { throw new Error('connect failed sk-zzz'); }; msg = ''; try { await AI.safeLlm(boom, { apiKey: 'sk-zzz' })('x'); } catch (e) { msg = e.message; } t('safeLlm hides the key in thrown errors', msg && !msg.includes('sk-zzz'));
    /* the whole core with the network dead and no model */
    const realFetch = globalThis.fetch; let netTouched = 0; globalThis.fetch = () => { netTouched++; throw new Error('network is down'); };
    const plan = await AI.plan('a zombie shooter with three levels', null); t('plan works with no model', plan && plan.title && plan.source === 'keywords');
    const made = await AI.make('a zombie shooter with three levels', base, null); t('make works with no model', !!made && !!(made.template || made.project || made.config));
    const art = await AI.artPlan('a pirate game', null); t('art plan works with no model', art.assets.length > 0 && art.source === 'keywords');
    const dead = AI.provider({ provider: 'llama' }, async () => { throw new Error('connection refused'); });
    const plan2 = await AI.plan('a racing game', AI.safeLlm(dead.llm)); t('a dead local server falls back to keywords instead of failing', plan2 && plan2.source === 'keywords');
    const art2 = await AI.artPlan('a pirate game', AI.safeLlm(dead.llm)); t('a dead server falls back for art too', art2.source === 'keywords' && /not reachable/.test(art2.note || ''));
    t('nothing touched the network', netTouched === 0); globalThis.fetch = realFetch;
    console.log('providers: ' + ok + ' passed, ' + bad + ' failed'); process.exit(bad ? 1 : 0);
})();
