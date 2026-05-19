Import("env")

def pre_buildfs(source, target, env):
    env.Execute("cd frontend; bun install; bun run build")

env.AddPreAction("$BUILD_DIR/littlefs.bin", pre_buildfs)
