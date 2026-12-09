exec(open('brawl_run.py').read())
tick(120); shot("title")
tap("a"); tick(20); shot("select")
tap("right"); tick(10); shot("select2"); tap("left"); tick(5)
tap("a"); tick(30); shot("vs")
tap("a"); tick(40); shot("intro")
tick(60); shot("fight0"); print(fighter(0), fighter(1))
# walk forward and jab
press(["right"]); tick(30); release_all(); shot("walk"); print(fighter(0), fighter(1))
for k in range(6):
    tap("a", 2, 10)
shot("jabs"); print(fighter(0), fighter(1))
# fireball: down, down-right, right + A
press(["down"]); tick(3); press(["right"]); tick(3); release_all(); press(["right"]); tick(1); press(["a"]); tick(2); release_all(); tick(14); shot("fireball")
print(fighter(0), fighter(1))
tick(200); shot("later"); print(fighter(0), fighter(1))
