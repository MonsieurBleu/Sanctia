#include <App.hpp>
#include <Subapps.hpp>
#include <EntityBlueprint.hpp>

#include <JoltIntegration/PhysicsDebugRenderer.hpp>
#include <PlayerController2.hpp>
#include <EnvironementGenerator.hpp>

PlayerController2 playerControl;

#include <User/StructureBinding.hpp>

Apps::PhysicsTestingApp::PhysicsTestingApp() : SubApps("Physics Testing")
{
    inputs.push_back(&
        InputManager::addEventInput(
            "input exemple", GLFW_KEY_ENTER, 0, GLFW_PRESS, [&]() {
                
                globals.simulationTime.toggle();

            },
            InputManager::Filters::always, false)
    );    

    JoltVulpine::useVelocityBasedMovement = true;

    if(JoltVulpine::useVelocityBasedMovement)
        NOTIF_MESSAGE("Using VERSION 2 deplacement")
    else 
        NOTIF_MESSAGE("Using VERSION 1 deplacement")

    inputs.push_back(&
        InputManager::addEventInput(
            "input exemple", GLFW_KEY_F, 0, GLFW_PRESS, [&]() {
                
                JoltVulpine::useVelocityBasedMovement = !JoltVulpine::useVelocityBasedMovement;

                if(JoltVulpine::useVelocityBasedMovement)
                    NOTIF_MESSAGE("Using VERSION 2 deplacement")
                else 
                    NOTIF_MESSAGE("Using VERSION 1 deplacement")

            },
            InputManager::Filters::always, false)
    );    

    inputs.push_back(&
        InputManager::addEventInput(
            "input exemple", GLFW_KEY_KP_SUBTRACT, 0, GLFW_PRESS, [&]() {
                if(!globals.simulationTime.isPaused())
                    globals.simulationTime.speed /= 2.f;
            },
            InputManager::Filters::always, false)
    );    

    inputs.push_back(&
        InputManager::addEventInput(
            "input exemple", GLFW_KEY_KP_ADD, 0, GLFW_PRESS, [&]() {
                if(!globals.simulationTime.isPaused())
                    globals.simulationTime.speed *= 2.f;
            },
            InputManager::Filters::always, false)
    );    


    for(auto &i : inputs)
        i->activated = false;
};

EntityRef Apps::PhysicsTestingApp::UImenu()
{
    return newEntity("PhysicsTesting APP MENU"
        , UI_BASE_COMP
        , WidgetBox()
    );
}

bool dither(ivec2 uvi, int lod)
{
    switch(lod)
    {
        case -1 : return true;
        case 0  : return true;
        case 1  : return uvi.x%2 == uvi.y%2;
        default : return uvi.x%(1<<lod) == 0 && uvi.y%(1<<lod) == 0;
    }
}


ObjectGroupRef models[4];
ObjectGroupRef grass;

void Apps::PhysicsTestingApp::init()
{
    const vec3 origin(-675, 37, -624);

    /***** Preparing App Settings *****/
    {
        // appRoot = newEntity("AppRoot", state3D(true));
        appRoot = newEntity("AppRoot", State3D());
        // App::setController(&orbitController);

        App::setController(&playerControl);

        GG::sun->shadowCameraSize = vec2(2048);
        // GG::sun->cameraResolution = vec2(1024);
        // ComponentModularity::addChild(
        //     *appRoot,
        //     GG::playerEntity = spawnEntity("Jolt Player", origin + vec3(0, 8, 0))
        // );

        HierarchyState3D s;
        s.position = origin + vec3(0, 8, 0);
        GG::playerEntity = spawnEntityToParent("Jolt Player", *appRoot, s);

        // ComponentModularity::synchronizeChildren(appRoot);
        
        // orbitController.position = vec3(0, 40, 0);
        // globals.currentCamera->setPosition(vec3(32, 64, 0));
    }
    
    
    for(int x = 0; x < 4; x++)
        for(int y = 0; y < 4; y++)
        {
                // ComponentModularity::addChild(*appRoot, 
                //     spawnEntity("Jolt Test Ball", origin + vec3(0, 8 + x, y) + (rand()%8)/8.f)
                // );
        
                // ComponentModularity::addChild(*appRoot, 
                //     spawnEntity("Jolt Test Suzanne", origin + vec3(4 + rand()%2, 8 + x, y) + (rand()%8)/8.f)
                // );

                // ComponentModularity::addChild(*appRoot, 
                //     spawnEntity("Jolt Player Alt", origin + vec3(4 + rand()%2, 8 + x, y) + (rand()%8)/8.f)
                // );
            }
        
    // ComponentModularity::addChild(*appRoot, spawnEntity("Jolt Test Scene", origin));
    HierarchyState3D s;
    s.position = origin;
    spawnEntityToParent("Jolt Test Scene", *appRoot, s);

    ComponentModularity::addChild(*appRoot, Blueprint::SpawnMainGameTerrain());
    

    bool spawnGrass = false;

    // if(spawnGrass)
    // {
    //     const float areaSize = (4096-512);

    //     // const float grassPatchSize = areaSize/sqrt(grassPatchCNT);
    //     // const float grassPatchSize = 22;
    //     const float grassPatchSize = 16;

    //     for(float i = -areaSize*0.5; i <= areaSize*0.5; i+=grassPatchSize)
    //     for(float j = -areaSize*0.5; j <= areaSize*0.5; j+=grassPatchSize)
    //     {
    //         vec2 pos = vec2(i, j);
    //         float h0 = getTerrainHeight(pos);

    //         ComponentModularity::addChild(*appRoot, spawnEntity(
    //             // "Grass Patch 2",
    //             "Grass Patch 4",
    //             // "Grass Patch 5",
    //             vec3(pos.y, h0, pos.x)
    //         ));
    //     }

    //     // ComponentModularity::ReparentChildren(*appRoot);
    // }
    if(spawnGrass)
    {
        std::string models[4] = {
            // "Grass Patch 4x64x64",
            // "Grass Patch 4x32x32",
            // "Grass Patch 2x16x16",
            // "Grass Patch 1x8x8"
            "Grass Patch 4x64x64",
            "Grass Patch 2x32x32",
            "Grass Patch 1x16x16",
            "Grass Patch 1x8x8"
        };

        for(int i = 0; i < 4; i++)
            Loader<ObjectGroup>::get(models[i]).
            getInstances()[0]
                .originalModel
                ->baseUniforms.add(ShaderUniform(float(i), 31));

        constexpr float patchSize = 16.f;
        constexpr int gridRes = 23;

        for(int i = -gridRes+1; i < gridRes; i++)
        for(int j = 0; j < gridRes; j++)
        {
            ivec2 uvi(i, j);
            vec2 uv(uvi);

            float d = length(uv/(float)gridRes);
            d = log2(max(2.f, 64.f*d))-2.f;
            int lod = max(floor(d), 0.f);

            // WARNING_MESSAGE(PRINTVAR(d), PRINTVAR(lod))

            if(lod >= 4) continue;

            EntityModel model = Loader<ObjectGroup>::get(models[lod]).copy();
            HierarchyState3D state;
            state.position = -vec3(uv.x, 0, uv.y)*patchSize;

            ComponentModularity::addChild(*appRoot, 
                newEntity("Grass Patch", State3D(state), state, model)
            );
        }
    }

    // {
    //     constexpr int gridDim = 128;
    
    //     int unDiscarded = 0;
    //     int total = 0;
    
    //     for(int i = -gridDim/2; i <= gridDim/2; i++)
    //     for(int j = -gridDim/2; j <= gridDim/2; j++)
    //     {
    //         ivec2 uvi(i, j);
    //         float d = length(vec2(uvi)/(float)gridDim)*16.0;
    //         d = log2(max(2.0, 4.0*d));
    //         int lod = floor(d)-1;

    //         bool d1 = dither(uvi, lod);
    //         // bool d2 = dither(uvi, lod+1);

    //         unDiscarded += d1;

    //         total++;
    //     }

    //     WARNING_MESSAGE(
    //         PRINTVAR(gridDim),
    //         PRINTVAR(total), 
    //         PRINTVAR(unDiscarded)
    //     )

    // }
    
    // JoltVulpine::jPhysicsSystem->OptimizeBroadPhase();

    JoltVulpine::enablePhysics = true;
    globals.simulationTime.resume();


    GrassGenerator::active = true;

    // WorldEnvironementGenerator::chunkSize = 16 * 2;

    // WorldEnvironementGenerator::init();

    // const int it = 128;

    // for(int i = 0; i < it*it; i++)
    // {
    //     ComponentModularity::addChild(*appRoot, newEntity("World Environement Generator - Chunk", EntityGroupInfo()));
    // }

    // WorldEnvironementGenerator::reGenerate(vec2(-2048), vec2(2048));

    // WorldEnvironementGenerator::multiFrameGen::refresh();

    VulpineBind<FlagOperator>
        ::Binder<float>(FlagOperator({
            .isUnary = true,
            .as_bool  = [](void *d){return *((float*)d) != 0.f;},
            .as_int   = [](void *d){return *((float*)d);},
            .as_float = [](void *d){return *((float*)d);},
            .as_vec2  = [](void *d){return vec2(*((float*)d));},
            .as_vec3  = [](void *d){return vec3(*((float*)d));},
            .as_string = [](void *d){return std::to_string(*(float*)d);}
        }))
            .virtualMember<float>("abs", [](float *f){return abs(*f);})
    ;
    
    VulpineBind<FlagOperator>
        ::Binder<vec2>(FlagOperator({
            .isUnary = true,
            .as_int = [](void *d){return ((vec2*)d)->x;},
            .as_float = [](void *d){return ((vec2*)d)->x;},
            .as_vec2 = [](void *d){return *(vec2*)d;},
            .as_vec3 = [](void *d){return *(vec3*)d;},
            .as_string = [](void *d){return glm::to_string(*(vec2*)d);}
        }))
            .member<&vec2::x>()
            .member<&vec2::y>()
            .virtualMember<vec3>("xxx", [](vec2 *v){return vec3(v->x, v->x, v->x);})
            .virtualMember<vec3>("xxy", [](vec2 *v){return vec3(v->x, v->x, v->y);})
            .virtualMember<vec3>("xyx", [](vec2 *v){return vec3(v->x, v->y, v->x);})
            .virtualMember<vec3>("xyy", [](vec2 *v){return vec3(v->x, v->y, v->y);})
            .virtualMember<vec3>("yxx", [](vec2 *v){return vec3(v->y, v->x, v->x);})
            .virtualMember<vec3>("yxy", [](vec2 *v){return vec3(v->y, v->x, v->y);})
            .virtualMember<vec3>("yyx", [](vec2 *v){return vec3(v->y, v->y, v->x);})
            .virtualMember<vec3>("yyy", [](vec2 *v){return vec3(v->y, v->y, v->y);})
            .virtualMember<vec2>("xx", [](vec2 *v){return vec2(v->x, v->x);})
            .virtualMember<vec2>("yy", [](vec2 *v){return vec2(v->y, v->y);})
            .virtualMember<vec2>("xy", [](vec2 *v){return vec2(v->x, v->y);})
            .virtualMember<vec2>("yx", [](vec2 *v){return vec2(v->y, v->x);})
            .virtualMember<float>("length", [](vec2 *v){return length(*v);})
            .virtualMember<float>("min", [](vec2 *v){return min(v->x, v->y);})
            .virtualMember<float>("max", [](vec2 *v){return max(v->x, v->y);})
    ;

    VulpineBind<FlagOperator>
        ::Binder<vec3>(FlagOperator({
            .isUnary = true,
            .as_int = [](void *d){return ((vec3*)d)->x;},
            .as_float = [](void *d){return ((vec3*)d)->x;},
            .as_vec2 = [](void *d){return vec2(*((vec3*)d));},
            .as_vec3 = [](void *d){return *(vec3*)d;},
            .as_string = [](void *d){return glm::to_string(*(vec3*)d);}
        }))
            .member<&vec3::x>()
            .member<&vec3::y>()
            .member<&vec3::z>()
            .virtualMember<vec3>("xxx", [](vec3 *v){return vec3(v->x, v->x, v->x);})
            .virtualMember<vec3>("xxy", [](vec3 *v){return vec3(v->x, v->x, v->y);})
            .virtualMember<vec3>("xxz", [](vec3 *v){return vec3(v->x, v->x, v->z);})
            .virtualMember<vec3>("xyx", [](vec3 *v){return vec3(v->x, v->y, v->x);})
            .virtualMember<vec3>("xyy", [](vec3 *v){return vec3(v->x, v->y, v->y);})
            .virtualMember<vec3>("xyz", [](vec3 *v){return vec3(v->x, v->y, v->z);})
            .virtualMember<vec3>("xzx", [](vec3 *v){return vec3(v->x, v->z, v->x);})
            .virtualMember<vec3>("xzy", [](vec3 *v){return vec3(v->x, v->z, v->y);})
            .virtualMember<vec3>("xzz", [](vec3 *v){return vec3(v->x, v->z, v->z);})
            .virtualMember<vec3>("yxx", [](vec3 *v){return vec3(v->y, v->x, v->x);})
            .virtualMember<vec3>("yxy", [](vec3 *v){return vec3(v->y, v->x, v->y);})
            .virtualMember<vec3>("yxz", [](vec3 *v){return vec3(v->y, v->x, v->z);})
            .virtualMember<vec3>("yyx", [](vec3 *v){return vec3(v->y, v->y, v->x);})
            .virtualMember<vec3>("yyy", [](vec3 *v){return vec3(v->y, v->y, v->y);})
            .virtualMember<vec3>("yyz", [](vec3 *v){return vec3(v->y, v->y, v->z);})
            .virtualMember<vec3>("yzx", [](vec3 *v){return vec3(v->y, v->z, v->x);})
            .virtualMember<vec3>("yzy", [](vec3 *v){return vec3(v->y, v->z, v->y);})
            .virtualMember<vec3>("yzz", [](vec3 *v){return vec3(v->y, v->z, v->z);})
            .virtualMember<vec3>("zxx", [](vec3 *v){return vec3(v->z, v->x, v->x);})
            .virtualMember<vec3>("zxy", [](vec3 *v){return vec3(v->z, v->x, v->y);})
            .virtualMember<vec3>("zxz", [](vec3 *v){return vec3(v->z, v->x, v->z);})
            .virtualMember<vec3>("zyx", [](vec3 *v){return vec3(v->z, v->y, v->x);})
            .virtualMember<vec3>("zyy", [](vec3 *v){return vec3(v->z, v->y, v->y);})
            .virtualMember<vec3>("zyz", [](vec3 *v){return vec3(v->z, v->y, v->z);})
            .virtualMember<vec3>("zzx", [](vec3 *v){return vec3(v->z, v->z, v->x);})
            .virtualMember<vec3>("zzy", [](vec3 *v){return vec3(v->z, v->z, v->y);})
            .virtualMember<vec3>("zzz", [](vec3 *v){return vec3(v->z, v->z, v->z);})
            .virtualMember<vec2>("xx", [](vec3 *v){return vec2(v->x, v->x);})
            .virtualMember<vec2>("yy", [](vec3 *v){return vec2(v->y, v->y);})
            .virtualMember<vec2>("zz", [](vec3 *v){return vec2(v->z, v->z);})
            .virtualMember<vec2>("xz", [](vec3 *v){return vec2(v->x, v->z);})
            .virtualMember<vec2>("xy", [](vec3 *v){return vec2(v->x, v->y);})
            .virtualMember<vec2>("yz", [](vec3 *v){return vec2(v->y, v->z);})
            .virtualMember<vec2>("yx", [](vec3 *v){return vec2(v->y, v->x);})
            .virtualMember<vec2>("zx", [](vec3 *v){return vec2(v->z, v->x);})
            .virtualMember<vec2>("zy", [](vec3 *v){return vec2(v->z, v->y);})
            .virtualMember<float>("length", [](vec3 *v){return length(*v);})
            .virtualMember<float>("min", [](vec3 *v){return min(v->x, min(v->y, v->z));})
            .virtualMember<float>("max", [](vec3 *v){return max(v->x, max(v->y, v->z));})
            .virtualMember<quat>("quat", [](vec3 *v){return quat(*v);})
    ;

    vec3 interestingVector = vec3(6, 7, 8);

    VulpineBind<FlagOperator>::Iterator i(&interestingVector);

    // for(auto &j : i.getNode()->branches)
    // {
    //     auto k = i.branch(std::string(j.first).c_str());
    //     std::cout << k.getNode()->name << " : " << j.first << " = " << k.getNode()->as_string(k.getData()) << "\n";
    // }
}

void Apps::PhysicsTestingApp::update()
{
    // WorldEnvironementGenerator::multiFrameGen::update();

    // ComponentModularity::synchronizeChildren(appRoot);

    /* 
        UPDATING ORBIT CONTROLLER ACTIVATION 
    */
    // vec2 screenPos = globals.mousePosition();
    // screenPos = (screenPos/vec2(globals.windowSize()))*2.f - 1.f;

    // auto &box = EDITOR::MENUS::GameScreen->comp<WidgetBox>();
    // vec2 cursor = ((screenPos-box.min)/(box.max - box.min));

    // if(cursor.x < 0 || cursor.y < 0 || cursor.x > 1 || cursor.y > 1)
    //     globals.currentCamera->setMouseFollow(false);
    // else
    //     globals.currentCamera->setMouseFollow(true);

    // ERROR_MESSAGE(&JoltVulpine::jPhysicsSystem)

    // NOTIF_MESSAGE(globals.currentCamera->getPosition())
    // NOTIF_MESSAGE(GG::playerEntity->comp<state3D>().position)

    GG::draw->drawSphere(GG::playerEntity->comp<ComplexMovements>().closestSurface, 0.20);
    GG::draw->drawSphere(GG::playerEntity->comp<ComplexMovements>().closestEdge, 0.20, 0.f, ModelState3D(), vec3(1, 0.5, 0));
    GG::draw->drawSphere(GG::playerEntity->comp<ComplexMovements>().closestWall, 0.20, 0.f, ModelState3D(), vec3(0, 1, 0));

    // NOTIF_MESSAGE(
    //     GG::playerEntity->comp<AnimationControllerRef>()->getCurrentAnimation()->getName()
    // )

    JoltVulpine::useVelocityBasedMovement = true;
}


void Apps::PhysicsTestingApp::clean()
{
    globals.simulationTime.pause();
    globals.simulationTime.speed = 1.f;
    JoltVulpine::enablePhysics = false;

    globals.currentCamera->setMouseFollow(false);
    globals.currentCamera->setPosition(vec3(0));
    globals.currentCamera->setDirection(vec3(-1, 0, 0));

    NOTIF_MESSAGE(PRINTVAR(WorldEnvironementGenerator::root.use_count()))
    WorldEnvironementGenerator::clear();

    appRoot = EntityRef();
    App::setController(nullptr);

    GG::sun->shadowCameraSize = vec2(0, 0);
}

