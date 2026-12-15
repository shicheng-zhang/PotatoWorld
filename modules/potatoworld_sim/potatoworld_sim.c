/* PotatoWorld simulation tick module ("potatoworld-sim") — MPI ABI 2.
 *
 * Determinism: marked NON-deterministic. The core is still ported from the
 * v10S standalone layer and uses libm floorf/fabsf/sqrtf/fminf/fmaxf; it has
 * not been routed through core/det_math.h yet. Same machine + same libm is
 * stable, but the module makes no cross-libm bit-identical claim.
 *
 * Hook placement in physics_world_step:
 *  - pre_step  fires before integration: gameplay survival/falling/break.
 *  - post_step fires after pose integration + boundary/depenetration:
 *              OBB/sphere rigidbody-voxel collision (mirrors the old
 *              simulation.c call site right after position integration).
 */

#include "modules/potatoworld_sim/potatoworld_sim.h"
#include "core/physics_world.h"
#include <stddef.h>

static int potatoworld_sim_attach (mpe_world_t *world, void **mod_state) {
    (void) world;
    if (!mod_state) {
        return -1;
    }
    potatoworld_state_t *state = potatoworld_create (POTATOWORLD_DEFAULT_SEED);
    if (!state) {
        return -1;
    }
    *mod_state = state;
    return 0;
}

static void potatoworld_sim_detach (mpe_world_t *world, void *mod_state) {
    (void) world;
    potatoworld_destroy ((potatoworld_state_t *) mod_state);
}

static void potatoworld_sim_pre_step (mpe_world_t *world, float dt, void *mod_state) {
    (void) world;
    if (!mod_state) {
        return;
    }
    potatoworld_update ((potatoworld_state_t *) mod_state, dt);
}

static void potatoworld_sim_post_step (mpe_world_t *world, float dt, void *mod_state) {
    (void) dt;
    if (!world || !mod_state) {
        return;
    }
    potatoworld_rigidbody_voxel_collide ((potatoworld_state_t *) mod_state,
                                          (physics_world *) world);
}

potatoworld_state_t *potatoworld_sim_state (mpe_world_t *world) {
    if (!world) {
        return NULL;
    }
    void *live = NULL;
    if (!physics_world_module_live_state ((physics_world *) world, &mpe_module_desc, &live)) {
        return NULL;
    }
    return (potatoworld_state_t *) live;
}

const mpe_module_desc_t mpe_module_desc = {
    .abi = MPE_MODULE_ABI,
    .name = POTATOWORLD_SIM_MODULE_NAME,
    .version = "1.0",
    .kind = "generic",
    .deterministic = false,
    .attach = potatoworld_sim_attach,
    .detach = potatoworld_sim_detach,
    .pre_step = potatoworld_sim_pre_step,
    .post_step = potatoworld_sim_post_step,
    .stage_detach = 0, /* tick-only module: no foreign broadphase/solver state */
};
