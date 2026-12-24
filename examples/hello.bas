# BASIC-360 3D collision demo
print("Approaching the wall...")

visible("player", 0, 0, 0, 1, 1, 1)
hitbox("wall", 3, 0, 0, 1, 3, 5)

step = 0
while step < 5:
    move("player", 1, 0, 0)
    if collides("player", "wall"):
        print("Collision! The player reached the wall.")
        step = 5
    else:
        print("Moving...")
        step = step + 1

print("Demo complete.")