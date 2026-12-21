#
# This file is the default set of rules to compile a Pebble application.
#
# Feel free to customize this to your needs.
#
import os.path

top = '.'
out = 'build'
# Debug builds use their own UUID so they install beside the release app (DESIGN.md §14.4).
DEBUG_UUID = 'ca45738d-d925-4a21-926a-4f23dd10ba4d'


def apply_build_variant(ctx):
    mode = getattr(ctx.options, 'mode', 'release')
    if mode == 'release':
        ctx.env.BUNDLE_NAME = 'break-speed.pbw'
        return

    for env in [ctx.env] + list(ctx.all_envs.values()):
        if not hasattr(env, 'PROJECT_INFO'):
            continue
        project_info = dict(env.PROJECT_INFO)
        project_info.update({
            'name': 'break-speed-' + mode,
            'uuid': DEBUG_UUID,
            'displayName': 'Pool Break Speed Debug',
            'shortName': 'Pool Break Speed Debug',
            'longName': 'Pool Break Speed Debug',
        })
        env.PROJECT_INFO = project_info
        env.append_value('DEFINES', ['BREAKSPEED_DEBUG=1'])
        env.append_value('CFLAGS', ['-Og', '-g'])

    ctx.env.BUNDLE_NAME = 'break-speed-' + mode + '.pbw'


def options(ctx):
    ctx.load('pebble_sdk')
    ctx.add_option('--mode', dest='mode', default='release', choices=('release', 'debug'),
                   help='Build mode: release (default) or debug')


def configure(ctx):
    """
    This method is used to configure your build. ctx.load(`pebble_sdk`) automatically configures
    a build for each valid platform in `targetPlatforms`. Platform-specific configuration: add your
    change after calling ctx.load('pebble_sdk') and make sure to set the correct environment first.
    Universal configuration: add your change prior to calling ctx.load('pebble_sdk').
    """
    ctx.load('pebble_sdk')
    apply_build_variant(ctx)


def build(ctx):
    ctx.load('pebble_sdk')
    apply_build_variant(ctx)

    build_worker = os.path.exists('worker_src')
    binaries = []

    cached_env = ctx.env
    for platform in ctx.env.TARGET_PLATFORMS:
        ctx.env = ctx.all_envs[platform]
        ctx.set_group(ctx.env.PLATFORM_NAME)
        app_elf = '{}/pebble-app.elf'.format(ctx.env.BUILD_DIR)
        ctx.pbl_build(source=ctx.path.ant_glob('src/c/**/*.c'), target=app_elf, bin_type='app')

        if build_worker:
            worker_elf = '{}/pebble-worker.elf'.format(ctx.env.BUILD_DIR)
            binaries.append({'platform': platform, 'app_elf': app_elf, 'worker_elf': worker_elf})
            ctx.pbl_build(source=ctx.path.ant_glob('worker_src/c/**/*.c'),
                          target=worker_elf,
                          bin_type='worker')
        else:
            binaries.append({'platform': platform, 'app_elf': app_elf})
    ctx.env = cached_env

    ctx.set_group('bundle')
    ctx.pbl_bundle(binaries=binaries,
                   js=ctx.path.ant_glob(['src/pkjs/**/*.js',
                                         'src/pkjs/**/*.json',
                                         'src/common/**/*.js']),
                   js_entry_file='src/pkjs/index.js')
