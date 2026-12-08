#include "ECS/ComponentTypeScripting.hpp"
#include "NavLocomotion.hpp"
#include "Navigation/NavMesh.hpp"
#include "Navigation/NavServer.hpp"
#include <fstream>
#include <thread>

#include <bit>

#include <Utils.hpp>
#include <MathsUtils.hpp>
#include <Game.hpp>
#include <Globals.hpp>
// #include <GameObject.hpp>
#include <AssetManager.hpp>
#include <Audio.hpp>
#include <CompilingOptions.hpp>
#include <Constants.hpp>
#include <EntityBlueprint.hpp>
#include <Helpers.hpp>
#include <MathsUtils.hpp>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/string_cast.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/random.hpp>

#include <AnimationBlueprint.hpp>
#include <Graphics/Animation.hpp>
#include <Graphics/Skeleton.hpp>

#include <JoltIntegration/PhysicsDebugRenderer.hpp>

#include <PhysicsGlobals.hpp>
#include <Subapps.hpp>
#include <Settings.hpp>

#include <Scripting/ScriptInstance.hpp>
#include <SanctiaLuaBindings.hpp>

#include <Scripting/ScriptInstance.hpp>


#include <FenceGPU.hpp>

#include <cmath>

#include <EnvironementGenerator.hpp>

#include <Flags.hpp>
#include "ModManager.hpp"



void Game::mainloop()
{
    /****** Loading Script Related States ******/
    threadStateName = "Main Thread";
    threadState.open_libraries(
        sol::lib::base, 
        sol::lib::coroutine, 
        sol::lib::string, 
        sol::lib::io,
        sol::lib::math,
        sol::lib::jit
    );

    // threadState.set_exception_handler(&my_exception_handler);
    globals.enablePhysics = false;
    
    SanctiaLuaBindings::bindAll(threadState);
    std::thread physicsThreads(&Game::physicsLoop, this);

    std::jthread physicsThreads2([this](std::stop_token st) { physicsLoop2(st); });

    VulpineNav::NavMesh::Init();
    VulpineNav::NavServer::Init();

    /****** Loading Models and setting up the scene ******/
    globals.simulationTime.pause();
    
    GG::skybox = newModel(skyboxMaterial);
    
    GG::skybox->loadFromFolder("data/commons/models/skybox/", false, false);

    // GG::skybox->invertFaces = true;
    GG::skybox->depthWrite = true;
    GG::skybox->state.frustumCulled = false;
    GG::skybox->state.scaleScalar(1E6);
    GG::skybox->uniforms.add(ShaderUniform(&GG::skyboxType, 32));
    scene.add(GG::skybox);

    // Texture2D EnvironementMap = Texture2D().loadFromFile("data/commons/HDRIs/quarry_cloudy_2k.jpg").generate();
    // Texture2D EnvironementMap = Loader<Texture2D>::get("IndoorEnvironmentHDRI004_4K-TONEMAPPED");
    Texture2D EnvironementMap = Loader<Texture2D>::get("IndoorEnvironmentHDRI008_4K-TONEMAPPED");
    
    // DirectionLight test;
    // std::cout << test.getAttribAddr() << "\n";

    SceneDirectionalLight sunLight(new DirectionLight);

    sunLight-> setColor(vec3(1))
                .setDirection(normalize(vec3(-1.0, -1.0, 0.0)))
                .setIntensity(1.0);

    GG::sun = sunLight;

    // GG::sun->cameraResolution = vec2(2048);
    GG::sun->cameraResolution = vec2(2048);
    // GG::sun->cameraResolution = vec2(4096);
    GG::sun->shadowCameraSize = vec2(64);
    GG::sun->activateShadows();
    scene.add(sunLight);

    GG::moon = newDirectionLight();

    GG::moon->setColor(0.25f*vec3(0.6, 0.9, 1.0));

    GG::moon->cameraResolution = vec2(2048);
    GG::moon->shadowCameraSize = vec2(256);
    // GG::moon->activateShadows();

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_DEPTH_TEST);
    glLineWidth(1.0);

    // for(int i = 0; i < 2; i++)
    // {
    //     SceneDirectionalLight tmpLight = newDirectionLight(DirectionLight()
    //                                                     // .setColor(vec3(0xFF, 0xBF, 0x7F) / vec3(255))
    //                                                     .setColor(vec3(1))
    //                                                     .setDirection(normalize(vec3(-1.0, -1.0, 0.0)))
    //                                                     .setIntensity(1.0));

    //     tmpLight->cameraResolution = vec2(2048);
    //     tmpLight->shadowCameraSize = vec2(256 * (1<<(i+1)));
    //     WARNING_MESSAGE(256 * (1<<(i+1))*0.75);
    //     tmpLight->activateShadows();
    //     scene.add(tmpLight);
    // }

    GlobalComponentToggler<LevelOfDetailsInfos>::activated = true;

    // renderBuffer.clearColor = VulpineColorUI::DarkBackgroundCol<or2;
    // screenBuffer2D.clearColor = VulpineColorUI::DarkBackgroundColor2Opaque;


    /****** Setting Up Debug UI *******/
    FastUI_context ui(fuiBatch, FUIfont, scene2D, defaultFontMaterial);
    ui.spriteMaterial = Loader<MeshMaterial>::get("sprite");
    VulpineBlueprintUI::UIcontext = WidgetUI_Context{&ui};

    ui.colorTitleBackground.a = 0.9f;

    float widgetTileSPace = 0.01;
    float controLWidgetSize = 0.08f;

    EDITOR::MENUS::GameScreen = gameScreenWidget = newEntity("Game Screen Widget"
        , WidgetUI_Context{&ui}
        , WidgetState()
        , WidgetBox(vec2(0, +1), vec2(0, +1))
        , WidgetText(U" ")
        , EntityGroupInfo({
            EDITOR::MENUS::AppChoice =
                newEntity("Application Choice Menu"
                    , WidgetUI_Context{&ui}
                    , WidgetState()
                    , WidgetBox(vec2(-1, 1 - widgetTileSPace), vec2(-1.1 + widgetTileSPace, -1 - widgetTileSPace))
                    // , WidgetBackground()
                    , WidgetStyle().setbackgroundColor1(VulpineColorUI::DarkBackgroundColor1).setbackGroundStyle(UiTileType::SQUARE_ROUNDED)
                    ), 
            EDITOR::MENUS::AppControl = 
                newEntity("Current Application Controls"
                    , WidgetUI_Context{&ui}
                    , WidgetState()
                    , WidgetBox(vec2(-1, 1 - widgetTileSPace), vec2(1.f + widgetTileSPace, 1.f + widgetTileSPace + controLWidgetSize))
                    // , WidgetBackground()
                    , WidgetStyle().setbackgroundColor1(VulpineColorUI::DarkBackgroundColor1).setbackGroundStyle(UiTileType::SQUARE_ROUNDED)
                    ),
            EDITOR::MENUS::GlobalControl = 
                newEntity("Global Controls"
                    , WidgetUI_Context{&ui}
                    , WidgetState()
                    , WidgetBox(vec2(-1, 1 - widgetTileSPace), vec2(1.f + 2.f*widgetTileSPace + controLWidgetSize, 1.f + 2.f*widgetTileSPace + 2.f*controLWidgetSize))
                    // , WidgetBackground()
                    , WidgetStyle().setbackgroundColor1(VulpineColorUI::DarkBackgroundColor1).setbackGroundStyle(UiTileType::SQUARE_ROUNDED)
                    ),
            EDITOR::MENUS::GlobalInfos =
                newEntity("Global Informations"
                    , WidgetUI_Context{&ui}
                    , WidgetState()
                    , WidgetBox(vec2(-1, 1 - widgetTileSPace), vec2(1.f + 3.f*widgetTileSPace + 2.f*controLWidgetSize, 1.9-widgetTileSPace))
                    // , WidgetBackground()
                    , WidgetStyle().setbackgroundColor1(VulpineColorUI::DarkBackgroundColor1)
                    ),
            EDITOR::MENUS::AppMenu =
                newEntity("Current Application Menus"
                    , WidgetUI_Context{&ui}
                    , WidgetState()
                    , WidgetBox(vec2(-2 + widgetTileSPace, -1 - widgetTileSPace), vec2(-1.1 + widgetTileSPace, 1.9-widgetTileSPace))
                    // , WidgetBackground()
                    , WidgetStyle().setbackgroundColor1(VulpineColorUI::DarkBackgroundColor1)
                    ),
                }
            )
        );


    // gameScreenWidget->set<WidgetBox>(WidgetBox(vec2(-0.33333, 1), vec2(-0.90, 0.40)));
    
    editorModeEnable = !Settings::devMode;
    toggleEditorMode();

    finalProcessingStage.addUniform(ShaderUniform((vec4 *)&gameScreenWidget->comp<WidgetBox>().displayMin, 12));

    // EDITOR::MENUS::GlobalInfos->comp<WidgetStyle>().setautomaticTabbing(1);

    // for(int i = 0; i < 5; i++)
    // ComponentModularity::addChild(*EDITOR::MENUS::GlobalInfos,
    //     VulpineBlueprintUI::Toggable("Ingo Stat Helper"
    //         , "icon_idcard"
    //         , WidgetButton::InteractFunc([](float v){
    //             GlobalComponentToggler<InfosStatsHelpers>::activated = !GlobalComponentToggler<InfosStatsHelpers>::activated;
    //         })
    //         , WidgetButton::UpdateFunc([](){
    //             return GlobalComponentToggler<InfosStatsHelpers>::activated ? 0.f : 1.f;
    //         })
    //     )
    // );

    // ComponentModularity::addChild(*EDITOR::MENUS::GlobalInfos,
    //     VulpineBlueprintUI::TimerPlot(globals.appTime, VulpineColorUI::HightlightColorOrange)
    // );

    // ComponentModularity::addChild(*EDITOR::MENUS::GlobalInfos,
    //     VulpineBlueprintUI::TimerPlot(physicsTimer, VulpineColorUI::HightlightColorCyan)
    // );

    // ComponentModularity::addChild(*EDITOR::MENUS::GlobalInfos,
    //     VulpineBlueprintUI::TimerPlot(globals.cpuTime, VulpineColorUI::HightlightColorPink)
    // );

    // ComponentModularity::addChild(*EDITOR::MENUS::GlobalInfos,
    //     VulpineBlueprintUI::TimerPlot(globals.gpuTime, VulpineColorUI::HightlightColorYellow)
    // );

    float TitleTabSize = 0.775f;

    EntityRef GlobalInfosTitleTab = newEntity("Global Infos Title Tab"
        , WidgetUI_Context{&ui}
        , WidgetState()
        , WidgetBox(vec2(-1, 1), vec2(-1, -TitleTabSize))
        // , WidgetBackground()
        , WidgetStyle()
            .setautomaticTabbing(1)
            .setbackgroundColor1(VulpineColorUI::DarkBackgroundColor1)
            .setbackGroundStyle(UiTileType::SQUARE_ROUNDED)
    );
    
    EntityRef GlobalInfosSubTab = newEntity("Global Infos Sub Tab"
        , WidgetUI_Context{&ui}
        // , WidgetState()
        , WidgetBox(vec2(-1, 1), vec2(-TitleTabSize, 1))
        // , WidgetBackground()
        , WidgetStyle()
            // .setautomaticTabbing(1)
            // .setbackgroundColor1(VulpineColorUI::DarkBackgroundColor1)
            // .setbackGroundStyle(UiTileType::SQUARE_ROUNDED)
    );

    SubApps::GlobalInfosTitleTab = GlobalInfosTitleTab;
    SubApps::GlobalInfosSubTab = GlobalInfosSubTab;


    VulpineBlueprintUI::AddToSelectionMenu(
        GlobalInfosTitleTab, GlobalInfosSubTab, 
        Blueprint::EDITOR_ENTITY::INO::GlobalBenchmarkScreen(),
        "Global Benchmark", ""
    );

    VulpineBlueprintUI::AddToSelectionMenu(
        GlobalInfosTitleTab, GlobalInfosSubTab, 
        Blueprint::EDITOR_ENTITY::INO::SystemsPreciseBenchmarkScreen(),
        "Systems Benchmark", ""
    );


    // VulpineBlueprintUI::AddToSelectionMenu(
    //     GlobalInfosTitleTab, GlobalInfosSubTab, 
    //     Blueprint::EDITOR_ENTITY::INO::DebugConsole(),
    //     "Debug Console", ""
    // );

    VulpineBlueprintUI::AddToSelectionMenu(
        GlobalInfosTitleTab, GlobalInfosSubTab,
        VulpineBlueprintUI::SceneInfos(scene),
        "3D Scene Infos", ""
    );

    VulpineBlueprintUI::AddToSelectionMenu(
        GlobalInfosTitleTab, GlobalInfosSubTab,
        VulpineBlueprintUI::SceneInfos(scene2D),
        "2D Scene Infos", ""
    );

    VulpineBlueprintUI::AddToSelectionMenu(
        GlobalInfosTitleTab, GlobalInfosSubTab, 
        Blueprint::EDITOR_ENTITY::INO::AmbientControls(),
        "Ambient Controls", ""
    );

    std::unordered_map<std::string, EntityRef> activeInputsList;

    VulpineBlueprintUI::AddToSelectionMenu(
        GlobalInfosTitleTab, GlobalInfosSubTab,
        VulpineBlueprintUI::StringListSelectionMenu(
            "Active Inputs List",
            activeInputsList,
            [](Entity *e, float f){},
            [](Entity *e){
                
                if(e->has<EntityGroupInfo>())
                {
                    auto parent = e->comp<EntityGroupInfo>().parent;

                    if(parent && parent->comp<EntityGroupInfo>().children.size() == 1)
                    {
                        std::string &fullstr = e->comp<EntityInfos>().name;
                        std::string category, name, inputstr;

                        int endlinecnt = 0;
                        for(auto c : fullstr)
                        {
                            if(c == '\n')
                                endlinecnt ++;
                            else
                            if(endlinecnt == 0)
                                category += c;
                            else
                            if(endlinecnt == 1)
                                name += c;
                            else
                                inputstr += c;
                        }
                        
                        parent->comp<WidgetStyle>().setautomaticTabbing(0);

                        ComponentModularity::addChild(*parent, newEntity("Category Str"
                            , UI_BASE_COMP
                            , WidgetBox(vec2(-1, -0.5), vec2(-1, 1))
                            , WidgetText(UFTconvert.from_bytes(category))
                            , WidgetStyle()
                                .settextColor1(VulpineColorUI::HightlightColorOrange)
                        ));
                        
                        auto &box = e->comp<WidgetBox>();
                        box.set(vec2(-0.5, 0.5), vec2(box.initMin.y, box.initMax.y));
                        e->comp<WidgetText>().text = UFTconvert.from_bytes(name);

                        ComponentModularity::addChild(*parent, newEntity("Control Str"
                            , UI_BASE_COMP
                            , WidgetBox(vec2(0.5, 1), vec2(-1, 1))
                            , WidgetText(UFTconvert.from_bytes(inputstr))
                            , WidgetStyle()
                                .settextColor1(VulpineColorUI::HightlightColorCyan)
                        ));
                    }
                }
                
                if(e->comp<EntityGroupInfo>().children.empty())
                {

                    
                }

                // e->comp<WidgetText>().mesh->align = StringAlignment::CENTERED;

                return 0.f;
            },
            -2.f
        ),
        "Active Keybinds", ""
    );


    /* TODO : finish*/
    // VulpineBlueprintUI::AddToSelectionMenu(
    //     GlobalInfosTitleTab, GlobalInfosSubTab,

    //     newEntity("Scenes Infos Menu", 
    //         , WidgetUI_Context{&ui}
    //         , WidgetState()
    //         , WidgetBox()
    //         , Widget

    //     ),

    //     // VulpineBlueprintUI::SceneInfos(scene),

    //     "Scenes Infos", "VulpineIcon"
    // );

    GlobalInfosTitleTab->comp<EntityGroupInfo>().children[0]->comp<WidgetState>().statusToPropagate = ModelStatus::SHOW;


    ComponentModularity::addChild(*EDITOR::MENUS::GlobalInfos, GlobalInfosTitleTab);
    ComponentModularity::addChild(*EDITOR::MENUS::GlobalInfos, GlobalInfosSubTab);

    // EDITOR::MENUS::AppMenu->comp<WidgetStyle>().setautomaticTabbing(1);

    // for(int i = 0; i < 1; i++)
    // ComponentModularity::addChild(*EDITOR::MENUS::AppMenu,
    //     VulpineBlueprintUI::ColorSelectionScreen(
    //         "Sun color", 
    //         [&sun](){return vec3(sun->getInfos()._color);},
    //         [&sun](vec3 color){sun->setColor(color);}
    //     )
    // );

// #define TEST_ELEMENT_COMPONENT                                                                                         \
//     , WidgetUI_Context{&ui}, WidgetState(),                                                                            \
//         WidgetBox(vec2(-0.9, +0.9), vec2(+1.1, +2.6), WidgetBox::Type::FOLLOW_SIBLINGS_BOX), WidgetBackground(),       \
//         WidgetText(), WidgetButton(WidgetButton::Type::HIDE_SHOW_TRIGGER), WidgetStyle()

//     EntityRef first = newEntity(
//         "first", WidgetUI_Context{&ui}, WidgetState(), WidgetBox(vec2(-0.25, +0.25), vec2(-0.9, -0.8)),
//         WidgetBackground(), WidgetText(U"Titre important"),
//         WidgetButton(WidgetButton::Type::HIDE_SHOW_TRIGGER
//                      // WidgetButton::Type::CHECKBOX,
//                      // WidgetButton::func([](float v)
//                      // {
//                      //     // std::cout << v << "\n";
//                      //     GlobalComponentToggler<PhysicsHelpers>::activated =
//                      //     !GlobalComponentToggler<PhysicsHelpers>::activated;
//                      // })
//                      ),
//         WidgetStyle(),
//         EntityGroupInfo({
//             newEntity("Sous élément 1" TEST_ELEMENT_COMPONENT,
//                       EntityGroupInfo({
//                           newEntity("Sous élément 1-1" TEST_ELEMENT_COMPONENT),
//                           newEntity("Sous élément 1-2" TEST_ELEMENT_COMPONENT),
//                           newEntity("Sous élément 1-3" TEST_ELEMENT_COMPONENT),
//                           newEntity("Sous élément 1-4" TEST_ELEMENT_COMPONENT,
//                                     EntityGroupInfo({
//                                         newEntity("Sous élément 1-4-1" TEST_ELEMENT_COMPONENT),
//                                         newEntity("Sous élément 1-4-2" TEST_ELEMENT_COMPONENT),
//                                         newEntity("Sous élément 1-4-3" TEST_ELEMENT_COMPONENT),
//                                         newEntity("Sous élément 1-4-4" TEST_ELEMENT_COMPONENT),
//                                     })),
//                       })),
//             newEntity("Sous élément 2" TEST_ELEMENT_COMPONENT, EntityGroupInfo({
//                                                                    newEntity("Sous élément 2-1" TEST_ELEMENT_COMPONENT),
//                                                                    newEntity("Sous élément 2-2" TEST_ELEMENT_COMPONENT),
//                                                                    newEntity("Sous élément 2-3" TEST_ELEMENT_COMPONENT),
//                                                                    newEntity("Sous élément 2-4" TEST_ELEMENT_COMPONENT),
//                                                                })),
//             newEntity("Sous élément 3" TEST_ELEMENT_COMPONENT), newEntity("Sous élément 4" TEST_ELEMENT_COMPONENT),
//             // newEntity("Sous élément 5"
//             //     TEST_ELEMENT_COMPONENT
//             //     , WidgetBox(
//             //         vec2(-0.9, +0.9),
//             //         vec2(-2.5, -1.1),
//             //         WidgetBox::Type::FOLLOW_SIBLINGS_BOX
//             //     )
//             // ),
//         }));

//     ComponentModularity::addChild(*EDITOR::MENUS::AppMenu, first);

    // EDITOR::MENUS::AppControl->comp<WidgetStyle>().setautomaticTabbing(1);
    EDITOR::MENUS::AppChoice->comp<WidgetStyle>()
        .setautomaticTabbing(1)
        // .setuseInternalSpacing(true)
    ;
    EDITOR::MENUS::GlobalControl->comp<WidgetStyle>().setautomaticTabbing(1).setuseInternalSpacing(true);

    // ComponentModularity::addChild(*EDITOR::MENUS::GlobalControl,
    //     VulpineBlueprintUI::ValueInputSlider(
    //         "moon orbit time", 
    //         0, 1, 100, 
    //         [](Entity* e, float v)
    //         {
    //             float t = v;
    //             GG::moonOrbitTime = t;
    //         },
    //         [](Entity *e)
    //         {
    //             float t = GG::moonOrbitTime;
    //             return t;
    //         },
    //         [](std::u32string text)
    //         {
    //             float t = u32strtof2(text, GG::moonOrbitTime);
    //             GG::moonOrbitTime = t;
    //         }, 
    //         []()
    //         {
    //             float t = GG::moonOrbitTime;
    //             return ftou32str(t);
    //         }
    //     )
    // );

    // ComponentModularity::addChild(*EDITOR::MENUS::GlobalControl,
    //     VulpineBlueprintUI::Toggable(
    //         "Entity Infos Stats Helper", 
    //         "icon_idcard",
    //         [&](Entity *e, float v)
    //         {
    //             GlobalComponentToggler<InfosStatsHelpers>::activated =
    //                 !GlobalComponentToggler<InfosStatsHelpers>::activated;
    //         },
    //         [&](Entity *e)
    //         {
    //             return GlobalComponentToggler<InfosStatsHelpers>::activated  ? 0.f : 1.f;
    //         }
    //     )
    // );

    ComponentModularity::addChild(*EDITOR::MENUS::GlobalControl,
        VulpineBlueprintUI::Toggable2(
            "Pause Simulation", 
            "",
            [&](Entity *e, float v)
            {
                globals.simulationTime.toggle();
            },
            [&](Entity *e)
            {
                return globals.simulationTime.isPaused() ? 0.f : 1.f;
            }
        )
    );

    ComponentModularity::addChild(*EDITOR::MENUS::GlobalControl,
        VulpineBlueprintUI::Toggable2(
            "Show Physics Body", 
            "",
            [&](Entity *e, float v)
            {
                JoltVulpine::debugRendererActive = !JoltVulpine::debugRendererActive;

                if(!JoltVulpine::debugRendererActive)
                    for(auto m : JoltVulpine::debugRenderer->models)
                        m->resetInstances();
            },
            [&](Entity *e)
            {
                return JoltVulpine::debugRendererActive  ? 0.f : 1.f;
            }
        )
    );

    {
        ComponentModularity::addChild(*EDITOR::MENUS::GlobalControl,
            VulpineBlueprintUI::Toggable2(
                "Bloom", 
                "",
                [&](Entity *e, float v)
                {
                    // paintShaderPass.enableBloom = !paintShaderPass.enableBloom;
                    bool &b = ((BoolFlag *)Loader<Flag>::get("FancyLighting").flag.get())->value;
                    b = !b;
                },
                [&](Entity *e)
                {
                    return Loader<Flag>::get("FancyLighting").flag->as_bool() ? 0.f : 1.f;
                }
            )
        );
    }
    {
        ComponentModularity::addChild(*EDITOR::MENUS::GlobalControl,
            VulpineBlueprintUI::Toggable2(
                "AO", 
                "",
                [&](Entity *e, float v)
                {
                    paintShaderPass.enableAO = !paintShaderPass.enableAO;
                },
                [&](Entity *e)
                {
                    return paintShaderPass.enableAO? 0.f : 1.f;
                }
            )
        );
    }

    // ComponentModularity::addChild(*EDITOR::MENUS::GlobalControl,
    //     VulpineBlueprintUI::Toggable(
    //         "Physic Interpolation", 
    //         "",
    //         [](Entity *e, float v)
    //         {
    //             PG::doPhysicInterpolation = !PG::doPhysicInterpolation;
    //         },
    //         [](Entity *e)
    //         {
    //             return PG::doPhysicInterpolation ? 0.f : 1.f;
    //         }
    //     )
    // );

    // ComponentModularity::addChild(*EDITOR::MENUS::GlobalControl,
    //     VulpineBlueprintUI::Toggable(
    //         "Shader Hot Reload", 
    //         "",
    //         [](Entity *e, float v)
    //         {
    //             Game::doAutomaticShaderRefresh = !Game::doAutomaticShaderRefresh;
    //         },
    //         [](Entity *e)
    //         {
    //             return Game::doAutomaticShaderRefresh ? 0.f : 1.f;
    //         }
    //     )
    // );

    // ComponentModularity::addChild(*EDITOR::MENUS::GlobalControl,
    //     VulpineBlueprintUI::Toggable(
    //         "Script Hot Reload", 
    //         "",
    //         [](Entity *e, float v)
    //         {
    //             Game::doScriptHotReload = !Game::doScriptHotReload;
    //         },
    //         [](Entity *e)
    //         {
    //             return Game::doScriptHotReload ? 0.f : 1.f;
    //         }
    //     )
    // );

    ComponentModularity::addChild(*EDITOR::MENUS::GlobalControl,
        VulpineBlueprintUI::Toggable2(
            "Pré-Alpha World Regions", 
            "",
            [&](Entity *e, float v)
            {
                worldRegionHelperEnlable = worldRegionHelperEnlable ? 0 : 1;
            },
            [&](Entity *e)
            {
                return worldRegionHelperEnlable ? 0.f : 1.f;
            }
        )
    );

    ComponentModularity::addChild(*EDITOR::MENUS::GlobalControl,
        VulpineBlueprintUI::Toggable2(
            "Fog", 
            "",
            [&](Entity *e, float v)
            {
                PaintShaderPass::enableFog = PaintShaderPass::enableFog ? 0 : 1;
            },
            [&](Entity *e)
            {
                return PaintShaderPass::enableFog ? 0.f : 1.f;
            }
        )
    );

    // EDITOR::MENUS::GameScreen->comp<WidgetBox>().useClassicInterpolation = true;
    // EDITOR::MENUS::GameScreen->comp<WidgetBox>().smoothingAnimationSpeed = 1.f;
    
    // Apps::MainGameApp testsubapps1;
    // Apps::EntityCreator entityCreator;
    Apps::WorldEditorApp worldEditor;
    Apps::CharaApp charaApp;
    Apps::MaterialViewerApp materialView;
    Apps::AnimationApp animationViewer;
    Apps::AssetListViewer assetView;
    
    // Apps::BiomeApp BiomeApp;
    Apps::PhysicsTestingApp physicsTesting;

    Apps::CombatsApp combatsApps;
    
    // Apps::EventGraphApp eventGraph;
    // Apps::SceneMergeApp sceneMerge;
    Apps::LunaTesting lunaTest;
    // Apps::MovementDemo movementDemo;



    VulpineBlueprintUI::UserNotif::init(EDITOR::MENUS::GameScreen);
    // VulpineBlueprintUI::UserNotif::sent(
    //     VulpineColorUI::HightlightColorGreen, 
    //     "Hello", "Ligne 1", "Ligne 2", "Ligne 3"
    // );
    // VulpineBlueprintUI::UserNotif::sent(
    //     VulpineColorUI::HightlightColorYellow, 
    //     "Hello", "Ligne 1", "Ligne 2", "Ligne 3"
    // );

    // VulpineBlueprintUI::UserNotif::sent(
    //     VulpineColorUI::HightlightColorPurple, 
    //     "Hello", "Ligne 1", "Ligne 2", "Ligne 3"
    // );

    // VulpineBlueprintUI::UserNotif::sent(
    //     VulpineColorUI::HightlightColorRed, 
    //     "Hello", "Ligne 1", "Ligne 2", "Ligne 3"
    // );

    // SubApps::switchTo(materialView);

    // Apps::MainGameApp testsubapps2;
    // Apps::MainGameApp testsubapps3;
    // Apps::MainGameApp testsubapps4;




    /****** Creating Demo Player *******/



    
    // Entity* parent = readTest.get();



    // ComponentModularity::synchronizeChildren(*readTest);

    // ComponentModularity::mergeChildren(*readTest);

    // System<EntityGroupInfo>([&, this](Entity &entity)
    // {
    //     ComponentModularity::synchronizeChildren(entity);
    // });
    // }


    // ComponentModularity::SynchFuncs[0].element(GG::playerEntity, Blueprint::Zweihander());

    // /****** Last Pre Loop Routines ******/
    state = AppState::run;
    GrassGenerator::init();


    // Sword->meshes[0]->setMenu(menu, U"sword");

    // menu.batch();
    scene2D.updateAllObjects();
    fuiBatch->batch();
    fuiBatch->state.frustumCulled = false;
    // SSAO.disable();
    // Bloom.disable();

    glPointSize(3.f);

    // scene.add(SkeletonHelperRef(new SkeletonHelper(GG::playerEntity->comp<SkeletonAnimationState>())));

    // ObjectGroupRef dummy = Loader<ObjectGroup>::get("Dummy").copy();
    // dummy->state.setPosition(vec3(5, 0, 0));
    // scene.add(dummy);

    

    if (!Settings::lastOpenedApp.empty())
    {
        SubApps::switchTo(Settings::lastOpenedApp);      
    }


    // Loader<ScriptInstance>::get("test").run();

    // for (auto &m : Loader<MeshMaterial>::loadingInfos)
    //     Loader<MeshMaterial>::get(m.first);

    NAMED_TIMER(tmp_Timer)
    // Initialize the C random number generator
    srand(time(nullptr));


    /******  Main Loop ******/
    while (state != AppState::quit)
    {
        std::vector<BenchTimer> splits = {BenchTimer("Loop Start")};
        splits.back().start();

        #define NEW_SPLIT(name) splits.back().stop(); splits.push_back(BenchTimer(#name)); splits.back().start();

        // tmp_Timer.start();
        // system("clear");
        
        // std::cout << "========================================\n";
        
        // PG::doPhysicInterpolation = false;

        mainloopStartRoutine();

        NEW_SPLIT(INPUTS)

        for (GLFWKeyInfo input; inputs.pull(input); userInput(input), InputManager::processEventInput(input));
        std::vector<GLFWKeyInfo> gamepadInputs = InputManager::pollGamepad();
        for (auto &input : gamepadInputs) userInput(input), InputManager::processEventInput(input);
        InputManager::processContinuousInputs();

        NEW_SPLIT(PRE RENDER ROUTINE)

        mainloopPreRenderRoutine();

        NEW_SPLIT(2D RENDER)
        VulpineBlueprintUI::UserNotif::update();


        /* UI & 2D Render */
        glEnable(GL_BLEND);
        glEnable(GL_FRAMEBUFFER_SRGB);

        glDepthFunc(GL_GEQUAL);
        glEnable(GL_DEPTH_TEST);
        // glDisable(GL_DEPTH_TEST);

        // FenceGPU::list["Scene 2D Preparation"] = FenceGPU();

        fuiBatch->batch();
        screenBuffer2D.activate();
        if (!hideHUD)
        {
            scene2D.cull();

            // FenceGPU::list["Scene 2D Draw"] = FenceGPU();

            scene2D.draw(0, &screenBuffer2D);
            
            // glFlush();
            // FenceGPU::list["Scene 2D Draw End"] = FenceGPU();
        }
        screenBuffer2D.deactivate();

        // tmp_Timer.start();
        
        NEW_SPLIT(3D RENDER - SHADOWS)

        /* 3D Pre-Render */
        glDisable(GL_FRAMEBUFFER_SRGB);
        glDisable(GL_BLEND);
        glDepthFunc(GL_GREATER);
        glEnable(GL_DEPTH_TEST);
        
        // FenceGPU::list["Scene 3D Preparation"] = FenceGPU();


        scene.generateShadowMaps();
        globals.currentCamera = &camera;

        
        defferedBuffer->activate();
        // scene.cull();

        // occlusionPass.render(*globals.currentCamera);

        if (wireframe)
        {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            // GG::skybox->state.hide = ModelStatus::HIDE;
        }
        else
        {
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
            // GG::skybox->state.hide = ModelStatus::SHOW;
        }

        /* 3D Early Depth Testing */
        // scene.depthOnlyDraw(0, *globals.currentCamera, true);
        // glDepthFunc(GL_EQUAL);

        // tmp_Timer.stop();

        NEW_SPLIT(3D RENDER - CULL)

        /* 3D Render */
        EnvironementMap.bind(4);

        scene.genLightBuffer();
        // FenceGPU::list["Scene 3D Draw"] = FenceGPU();
        scene.cull();
        paintShaderPass.getFBO().bindTexture(2, 8);

        NEW_SPLIT(3D RENDER - DRAW)

        scene.draw(0, defferedBuffer);
        // FenceGPU::list["Scene 3D Draw End"] = FenceGPU();

        // occlusionPass.render(*globals.currentCamera);

        defferedBuffer->deactivate();

        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        // FenceGPU::list["Deffered Pass Draw"] = FenceGPU();
        paintShaderPass.render(*globals.currentCamera);

        /* Post Processing */
        defferedBuffer->bindTextures();
        // SSAO.render(*globals.currentCamera);
        // Bloom.render(*globals.currentCamera);

        // FenceGPU::list["Deffered Pass End"] = FenceGPU();

        /* Final Screen Composition */
        glViewport(0, 0, globals.windowWidth(), globals.windowHeight());
        finalProcessingStage.activate();

        if(GG::sun->shadowMap.getNBtextures())
            GG::sun->shadowMap.bindTexture(0, 6);
        // GG::moon->shadowMap.bindTexture(0, 6);
        screenBuffer2D.bindTexture(0, 7);
        paintShaderPass.getFBO().bindTexture(2, 8);
        paintShaderPass.FBO_AO.bindTexture(0, 3);
        paintShaderPass.FBO_Exposure_3.bindTexture(0, 9);
        ShaderUniform(&GG::skyboxType, 25).activate();
        // WARNING_MESSAGE(paintShaderPass.getFBO().getNBtextures())
        globals.drawFullscreenQuad();
        glFlush();
        
        
        NEW_SPLIT(GRASS GENERATOR)
        GrassGenerator::update();


        NEW_SPLIT(SHADER AND SCRIPT HOT RELOAD)
        
        // tmp_Timer.start();
        
    
        // plottest->push(globals.appTime.getDeltaMS());
        // plottest->updateData();

        // this allows us to close the window when pressing the close button
        if (glfwWindowShouldClose(globals.getWindow()))
            state = AppState::quit;


        // static unsigned int itcnt = 0;
        // itcnt++;

        float currentTime = globals.appTime.getElapsedTime();

        static float lastShaderRefreshTime = 0; 
        static float shaderRefreshLatence = 1;

        static float lastScriptRefreshTime = 0.125; // timer is offseted for scripts
        static float scriptRefreshLatence = 0.25;

        if (doAutomaticShaderRefresh)
        {
            if(currentTime-lastShaderRefreshTime > shaderRefreshLatence)
            {
                lastShaderRefreshTime = currentTime;

                NAMED_TIMER(shaderRefresh)

                for(auto &i : Shader::fileWatchers)
                {
                    i.second.second = i.second.first.hasChanged();
                }

                finalProcessingStage.reset();
                Bloom.getShader().reset();
                SSAO.getShader().reset();
                // depthOnlyMaterial->reset();
                skyboxMaterial->reset();
                skyboxMaterial.depthOnly->reset();

                paintShaderPass.getShader().reset();
                paintShaderPass.copyShader.reset();
                paintShaderPass.cloudShader.reset();
                paintShaderPass.bloomShader.reset();
                paintShaderPass.aoShader.reset();
                paintShaderPass.exposureShaderPass1.reset();
                paintShaderPass.exposureShaderPass2.reset();
                paintShaderPass.exposureShaderPass3.reset();
                paintShaderPass.exposureShaderPassCOPY.reset();

                ui.fontMaterial->reset();
                defaultSUIMaterial->reset();
                
                
                for (auto &m : Loader<MeshMaterial>::loadedAssets)
                {
                    m.second->reset();

                    if(m.second.depthOnly)
                        m.second.depthOnly->reset();
                }
            }
        }   

        if(doScriptHotReload)
        {
            for(auto &i : Loader<ScriptInstance>::loadedAssets)
            {
                if(i.second.filewatcher.hasChanged())
                {
                    i.second.triggerRecompileOnNextRun();
                }
            }
        }

        /* Flags Hot Reload*/
        {
            bool doReload = false;

            for(auto &j : Loader<Flags>::loadingInfos)
            {
                if(Loader<Flags>::loadedAssets[j.first].filewatcher.hasChanged())
                {
                    if(!doReload)
                    {
                        JoltVulpine::physicsMutex.lock();
                        doReload = true;
                        Loader<Flag>::loadedAssets.clear();
                    }

                    for(auto &k : AssetLoadInfos::assetList["Flag"])
                    {
                        for(auto l = k.second.begin(); l < k.second.end(); l++)
                        {
                            if(l->file.starts_with(j.second->buff->getSource()))
                            {
                                k.second.erase(l);
                                break;
                            }
                        }
                    }

                    auto filename = j.second->buff->getSource();
                    j.second->buff = VulpineTextBuffRef(new VulpineTextBuff(filename.c_str()));

                    Loader<Flags>::loadedAssets.erase(j.first);
                    Loader<Flags>::loadedAssets[j.first] = Loader<Flags>::loadingInfos[j.first]->loadFromInfos();

                }
            }
            
            if(doReload)
            {
                auto &flagVerList = AssetLoadInfos::assetList["Flag"];
                for(auto k = flagVerList.begin(); k != flagVerList.end();)
                {
                    if(!k->second.size())
                    {
                        k = flagVerList.erase(k);
                    }
                    else
                        k++;
                }

                loadAllInfos<Flag>("Flag");
                Flags::reportDormantHooks();
                JoltVulpine::physicsMutex.unlock();
            }

        }

        NEW_SPLIT(CONTROL LIST HELPER)

        /****** Refreshing Controls List helper
        ******/        
        std::vector<std::string> currentInputsListsTmp;
        for(auto &i : InputManager::eventInputs)
        {
            if(!i.activated) continue;

            std::string input = i.inputName + "\n**" + InputManager::getInputKeyString(i) + "**";

            bool isGlobal = true;
            for(auto &j : SubApps::getActiveAppInputs())
            {
                if(j == &i)
                {
                    input = SubApps::getActiveAppName() + "\n" + input;
                    isGlobal = false;
                    break;
                }
            }
            if(isGlobal)
                input = "~Global\n " + input;

            currentInputsListsTmp.push_back(input);

            auto elem = activeInputsList.find(input);
            
            if(elem == activeInputsList.end())
                activeInputsList[input] = EntityRef();
        }

        for(auto &i : InputManager::continuousInputs)
        {
            if(!i.activated) continue;

            std::string input = i.inputName + "\n**HOLD " + InputManager::getInputKeyString(i) + "**";

            bool isGlobal = true;
            for(auto &j : SubApps::getActiveAppInputs())
            {
                if(j == &i)
                {
                    input = SubApps::getActiveAppName() + "\n" + input;
                    isGlobal = false;
                    break;
                }
            }
            if(isGlobal)
                input = "~Global\n " + input;

            currentInputsListsTmp.push_back(input);

            auto elem = activeInputsList.find(input);
            
            if(elem == activeInputsList.end())
                activeInputsList[input] = EntityRef();
        }

        std::vector<std::string> inputsToBeRemovedTmp;
        for(auto &i : activeInputsList)
        {
            bool remove = true;
            for(auto &j : currentInputsListsTmp)
            if(i.first == j)
            {
                remove = false;
                break;
            }

            if(remove)
            {
                inputsToBeRemovedTmp.push_back(i.first);
            }
        }

        for(auto &i : inputsToBeRemovedTmp)
            activeInputsList.erase(i);

        // {

            

        //     // float theta = PI * (todayNorm * 2.f - 1.f);
        //     // float phi = 0;

        //     // Parameters for sun movement
        //     float latitude = radians(45.0f); // Example latitude (e.g., 45 degrees)
        //     float declination = radians(23.5f); // Max tilt of Earth's axis
        //     float maxElevation = PI / 2 - fabs(latitude - declination); // Adjust for seasonality if needed

        //     // Calculate theta (elevation) and phi (azimuth)
        //     float theta = maxElevation * sin(todayNorm * PI * 2.f - PI / 2.f); // Shift to center day at noon (PI/2 shift)
        //     float phi = todayNorm * 2.f * PI; // Azimuth angle across the sky

        //     sunDir = PhiThetaToDir(vec2(phi, theta));
        //     sun->setDirection(-sunDir);



        
        // }
        NEW_SPLIT(TIME OF DAY SUN LOGIC)

        /****** SUN / TIME OF DAY LOGIC
         * 
         *  TODO : move in another place
         * 
         * ***/
        {
            if (GG::timeOfDayCycleEnable) {
                float timeOfDayIncrement = globals.appTime.getDelta() * GG::timeOfDaySpeed;
                GG::timeOfDay += timeOfDayIncrement;
                GG::timeOfDay = fmod(GG::timeOfDay, 24.f);

                constexpr float moonOrbitTime = 27.321661f * 24.f;
                constexpr float moonOrbitIncrementPerTimeOfDay = 1.f / moonOrbitTime;

                float moonOrbitIncrement = timeOfDayIncrement * moonOrbitIncrementPerTimeOfDay;

                GG::moonOrbitTime += moonOrbitIncrement;
            }

            float timeNorm = GG::timeOfDay/24.f;


            constexpr double distanceToSun = 149.6e9;
            constexpr double planetRadius = 6371e3;
            constexpr double axialTilt = 23.44;
            constexpr double eccentricity = 0.0167;
            constexpr double orbitTilt = 7.25;

            constexpr double latitude = 43.6109;
            constexpr double longitude = 3.8761;

            // constexpr double orbitTime = fromDayMonth(10, 4);
            constexpr double orbitTime = 0.8;

            // adjust for sidereal time 
            double adjustedTime = fmod(timeNorm - 0.8 - (1.5f/24.f), 1.0);

            vec3 planetRotation = vec3(
                radians(axialTilt) * cos(adjustedTime * 2.0 * PI),
                adjustedTime * 2.0 * PI,
                radians(axialTilt) * sin(adjustedTime * 2.0 * PI)
            );

            planetRot = planetRotation;

            quat rotQuat = glm::quat(planetRotation);

            // quat axialTiltQuat = angleAxis((float)radians(axialTilt), vec3(0, 0, 1)); // Axial tilt
            // quat dailyRotationQuat = angleAxis((float)adjustedTime * 2.0f * (float)PI, vec3(0, 1, 0)); // Daily rotation

            // quat rotQuat = dailyRotationQuat * axialTiltQuat;

            // planetRot = glm::eulerAngles(rotQuat);

            vec3 surfPos = vec3(
                cos(radians(latitude)) * cos(radians(longitude)),
                sin(radians(latitude)),
                cos(radians(latitude)) * sin(radians(longitude))
            );

            vec3 surfPosTransformed = (rotQuat * surfPos) * (float)planetRadius;

            vec3 orbitPos = vec3(
                cos(orbitTime * 2.0 * PI) * distanceToSun * (1.0 - eccentricity * eccentricity),
                sin(orbitTime * 2.0 * PI) * distanceToSun * sin(radians(orbitTilt)),
                sin(orbitTime * 2.0 * PI) * distanceToSun * cos(radians(orbitTilt))
            );
            
            vec3 surfaceWorldPos = surfPosTransformed + orbitPos;
            vec3 sunPos = vec3(0);
            vec3 sunDirWorld = normalize(sunPos - surfaceWorldPos);

            
            vec3 surfaceNormal = normalize(surfPosTransformed);
            vec3 tangent = normalize(cross(surfaceNormal, vec3(0, 1, 0)));
            vec3 bitangent = normalize(cross(surfaceNormal, tangent));
            tangentSpace = mat3(tangent, surfaceNormal, bitangent); // ?? 👽
            // std::cout << "surf norm: vec3(" << surfaceNormal.x << ", " << surfaceNormal.y << ", " << surfaceNormal.z << ")\n"
            //           << "tangent: vec3(" << tangent.x << ", " << tangent.y << ", " << tangent.z << ")\n"
            //           << "bitangent: vec3(" << bitangent.x << ", " << bitangent.y << ", " << bitangent.z << ")\n"
            //           << "tangent space up: vec3(" << (tangentSpace * vec3(0, 1, 0)).x << ", " << (tangentSpace * vec3(0, 1, 0)).y << ", " << (tangentSpace * vec3(0, 1, 0)).z << ")\n\n\n\n"
            //           << std::flush;


            vec3 sunDirLocal = transpose(tangentSpace) * sunDirWorld;

            sunDirLocal = vec3(-sunDirLocal.z, sunDirLocal.y, sunDirLocal.x);

            
            // sunDir = vec3(sunDirLocal.x, sunDirLocal.z, sunDirLocal.y);
            sunDir = sunDirLocal;
            planetPos = orbitPos;
            
            if(GG::useCustomSunPos)
            {
                // sunDir = GG::customSunPos;
                // sunDir = normalize(vec3(1, 1, 0));
                
                sunDir = PhiThetaToDir(PI*vec2(2.*GG::customSunPhi, GG::customSunTheta));
            }
            
            // not sure about this theta
            float theta = acos(sunDir.y);
            float sunIntensity = smoothstep(-0.2f, 0.25f, sunDir.y);
            // float sunIntensity = smoothstep(-0.2f, 0.25f, theta);            
            
            // std::cout << "Sun intensity " << sunIntensity << "\n";
            
            vec3 sunColor = 
                mix(
                    // vec3(255, 198, 0)/255.f,

                    // vec3("#ff8c00"_rgb),

                    vec3("#ff0000"_rgb),

                    vec3("#ffffff"_rgb),

                    smoothstep(radians(7.5f), radians(15.f), theta)
                );

            vec3 sunLightDir = sunDir;

            if(sunDir.y < -0.25)
            {
                float nuebulaAlpha = smoothstep(0.25f, 0.35f, -sunDir.y);
                sunLightDir = normalize(vec3(0, 0.8, -1));
                sunColor = mix(sunColor, vec3(1, 0, 1), nuebulaAlpha);
                sunIntensity = 0.1*nuebulaAlpha;
            }

            sunLight->setColor(sunColor);
            sunLight->setIntensity(sunIntensity);
            sunLight->setDirection(-sunLightDir);

            // compute moon position and rotation

            constexpr double distanceToMoon = 384400e3;
            constexpr double moonOrbitTilt = 5.145 + orbitTilt;
            constexpr double moonOrbitEccentricity = 0.0549;
            

            moonPos = vec3(
                cos(GG::moonOrbitTime * 2.0 * PI) * distanceToMoon * (1.0 - moonOrbitEccentricity * moonOrbitEccentricity),
                sin(GG::moonOrbitTime * 2.0 * PI) * distanceToMoon * sin(radians(moonOrbitTilt)),
                sin(GG::moonOrbitTime * 2.0 * PI) * distanceToMoon * cos(radians(moonOrbitTilt))
            ); 

            vec3 moonDirWorld = normalize(moonPos);
            quat moonRotQuat = quatLookAt(moonDirWorld, vec3(0, 1, 0));

            moonRot = glm::eulerAngles(moonRotQuat);

            GG::moon->setDirection(-normalize(moonDirWorld * tangentSpace));
            GG::moon->setIntensity(0.25 * (1.0 - sunIntensity));
        }

        NEW_SPLIT(PHYSICS DEBUG RENDER)

        /****** 
            Updating Physics Debug Renderer
        ******/    
        if(JoltVulpine::debugRendererActive and JoltVulpine::jPhysicsSystem)
        {
            
            if(!JoltVulpine::debugRenderer)
                JoltVulpine::debugRenderer = new JoltVulpine::DebugRenderer();
        
            for(auto m : JoltVulpine::debugRenderer->models)
                m->resetInstances();

            // JoltVulpine::debugRendererSettings.mDrawShapeColor = JPH::BodyManager::EShapeColor::MotionTypeColor;
            JoltVulpine::debugRendererSettings.mDrawShapeColor = JPH::BodyManager::EShapeColor::SleepColor;
            // JoltVulpine::debugRendererSettings.mDrawShapeWireframe = false;

            class PhysicsDebugFilter : public JPH::BodyDrawFilter
            {
                public : 
                virtual bool ShouldDraw(const JPH::Body & inBody) const override
                {
                    Vvec3 pos(inBody.GetCenterOfMassPosition());
                    vec3 cpos(globals.currentCamera->getPosition());
                    vec3 cdir(globals.currentCamera->getDirection());

                    float d = distance(pos, cpos);

                    return d < 128.f;
                };
            };

            static PhysicsDebugFilter filter;

            JoltVulpine::physicsMutex.lock();
            JoltVulpine::jPhysicsSystem->DrawBodies(
                JoltVulpine::debugRendererSettings,
                JoltVulpine::debugRenderer,
                &filter
            );
            JoltVulpine::physicsMutex.unlock();
        }

        NEW_SPLIT(NAVIGATION SYNC)

        System<AgentNavigation, State3D>([&](Entity& entity, AgentNavigation& nav, State3D& state3D)
        {
            if (!nav.detail.initialized) return;

            VulpineNav::NavMesh::UpdateLoaderPosition(nav.detail.lastPos, state3D.position, nav.navmeshBuildPriority, nav.detail.loaderRadius);

            nav.detail.lastPos = state3D.position;

            UpdateAgentNavigation(nav, state3D.position);
        });

        VulpineNav::NavMesh::Tick();
        VulpineNav::NavServer::Tick();

        SanctiaNavigation::UpdateNavLocomotion();

        // tmp_Timer.stop();

        NEW_SPLIT(SUB APP UPDATE)

        SubApps::UpdateApps(); 
        
        // tmp_Timer.start();

        NEW_SPLIT(UI UPDATE)

        WidgetUI_Context uiContext = WidgetUI_Context(&ui);
        updateEntityCursor(globals.mousePosition(), globals.mouseLeftClickDown(), globals.mouseLeftClick(), uiContext);
        
        /* TODO : remove */
        // ComponentModularity::synchronizeChildren(first);
        ComponentModularity::synchronizeChildren(gameScreenWidget);
        updateWidgetsStyle();

        // tmp_Timer.stop(); // 1ms
        

        // float maxSlow = player1.getStats().reflexMaxSlowFactor;
        // float reflex = player1.getInfos().state.reflex;
        // globals.simulationTime.speed = maxSlow + (1.f - maxSlow) * (1.f - reflex * 0.01);

        // float scroll = globals.mouseScrollOffset().y;
        // float &preflex = GG::playerUniqueInfos->infos.state.reflex;
        // if (GG::playerUniqueInfos)
        //     preflex = clamp(preflex + scroll * 5.f, 0.f, 100.f);
        // globals.clearMouseScroll();

        // effects.update();

        if (GG::playerEntity && GG::playerEntity->comp<EntityStats>().alive)
            GG::playerEntity->comp<state3D>().lookDirection = camera.getDirection();


        /*****
            UPDATING LOD LEVEL
        */

        NEW_SPLIT(LOD UPDATE)

        int elementsCNT[QUADTREE_ITERATION] = {0};

        int fullyVisibleElements = 0;
        int partiallyVisibleElements = 0;

        int occludedElement;
        
        // scene.tree.root.recusriveCall([&](StaticSceneOctree::Node &n){
        //     if(n.drawElements[0])
        //         fullyVisibleElements += n.elements.size();

        //     if(!n.drawElements[0] )
        // });

        if(false)
        {
            scene.tree.root.recusriveCall([&](StaticSceneOctree::Node &n){
                // GG::draw->drawBox(
                //     n.middle-n.size*0.5f,
                //     n.middle+n.size*0.5f,
                //     0.f,
                //     ModelState3D(),
                //     hsv2rgb(vec3((float)(n.nodeDepth)/QUADTREE_ITERATION, 1.0, 1.0))
                // );
    
                // GG::draw->drawBoxFromHalfExtents(
                //     n.middle,
                //     n.size*0.5f,
                //     0.f,
                //     ModelState3D(),
                //     hsv2rgb(vec3((float)(n.nodeDepth)/QUADTREE_ITERATION, 1.0, 1.0))
                // );
            
                vec3 color = vec3(0, 1, 0);
    
                // if(n.status[2] == StaticSceneOctree::Node::CullingStatus::NotVisible)
                //     color = vec3(1, 0, 0);
    
                // if(n.status[2] == StaticSceneOctree::Node::CullingStatus::Undefined)
                //     color = vec3(1);
    
                // if(n.status[2] == StaticSceneOctree::Node::CullingStatus::PartiallyVisible)
                // {
                //     partiallyVisibleElements += n.elements.size();
                //     color = vec3(0, 1, 1);
                // }
    
                // if(n.status[2] == StaticSceneOctree::Node::CullingStatus::FullyVisible)
                // {
                //     fullyVisibleElements += n.elements.size();
                // }
    
                // if(color.r == 1.0) return;
                // // if(n.elements.empty()) return;
    
                // if(n.query)
                // {
                //     // n.query->getQueryResults();
    
                //     n.query->retreiveQueryResults();
    
                //     if(!n.query->getQueryResult())
                //         color = vec3(1, 0.5, 0);
    
                //     // ERROR_MESSAGE(n.query->getQueryResult());
                // }
    
                // elementsCNT[n.nodeDepth] += n.elements.size();
    
                float cnt = 1.0-min(n.elements.size()/1.f, 1.f);
                color = hsv2rgb(vec3(cnt*0.3, 1.0, 1.0));
                
                // color = hsv2rgb(vec3(n.nodeDepth*0.125, 1.0, 1.0));
    
                GG::draw->drawBoxFromHalfExtents(
                    n.middle,
                    n.size*0.5f,
                    0.f,
                    ModelState3D(),
                    color
                );
    
                // for(auto &i : n.childs)
                // {
                //     if(i and i->recursiveElementCounter == 0 and i->elements.empty())
                //         i = std::shared_ptr<StaticSceneOctree::Node>();
                // }
    
            });
    
            // tmp_Timer.stop();
    
            // NOTIF_MESSAGE("Octree elements repartition stats : ")
            // for(int i = 0; i < QUADTREE_ITERATION; i++)
            // {
            //     // std::cout << "depth " << i << " : " << elementsCNT[i] << "\n";
    
            //     std::cout << "depth " << i << " : ";
                
            //     int cnt = elementsCNT[i]/32 + 1;
            //     for(int j = 0; j < cnt; j++) std::cout << "#";
    
            //     std::cout << "\n";
            // }
            // std::cout << TERMINAL_TIMER << "\n\t" << "Fully Visible     : " << fullyVisibleElements;
            // std::cout << TERMINAL_TIMER << "\n\t" << "Partially Visible : " << partiallyVisibleElements;
            // std::cout << "\n\n";
        }
        // system("clear");
        // std::cout << "\n\n\n\n\n\n";
        // scene.tree.root.cull();

        // NOTIF_MESSAGE(scene.tree.toStr())

        // static NAMED_TIMER(LOOD_calcul)
        // LOOD_calcul.start();
        // System<EntityModel, LevelOfDetailsInfos, state3D>([&](Entity &entity)
        // if(false)
        
        // NOTIF_MESSAGE(ComponentGlobals::maxID[Component<HeightFieldDummyFlag>::category]);

        // const int frameDelay = 32;
        const int frameDelay = 32;
        System<EntityModel>([&](Entity &entity)
        {
            manageEntityLOD(entity);
        }, 
        frameDelay,
        globals.appTime.getUpdateCounter()%frameDelay
        );

        /*
            Update the instance count of every hair entity.

            Mandatory structure for the model : 
                - Instances are empty by default, and will be populated here
                - There is at least one children (LOD0)
                - The LOD0 contains the hair base model
                - Other LODs can exist but will not be affected
                - The LOD0 contains ONE instanced mesh
            
            This structure is basiccly what you arleady have by using the default
            way of importing models & entities.
            
            Hairs, Beard, Fur etc... are separate entities that have their own 
            setup and infos. This enable multislot hairstyles and greatly simplify
            this system.


            TODO : Add animation support
        */
        System<HairInfos, EntityModel>([](Entity &e, HairInfos &h, EntityModel &m)
        {
            if(m->getChildren().empty() or m->getChildren()[0]->getInstances().empty()) return;

            m->updateMeshesBoundingBox();
            auto aabb = m->getMeshesBoundingBox();
            vec3 middle = 0.5f*(aabb.first+aabb.second);
            float d = distance(globals.currentCamera->getPosition(), middle);
            int level = mix(31.0, 4.0, linearstep(4.0, 32.0, d));

            // level = 16;
            // NOTIF_MESSAGE(level)

            /*
                No need to re-created the instances if the size arleady match
            */
            if(level == m->getInstances().size())
            {
                int id = 0;
                for(auto &i : m->getInstances())
                    i.setUserData(h.toUserInfo(id++, level));

                return;
            }

            for(auto &i : m->getInstances())
            {
                i.originalModel->removeInstance(i.instance);
            }
            m->getInstances().clear();

            auto inst = m->getChildren()[0]->getInstances()[0];

            // Remove the default LOD0 instance if it was created, we don't need it here
            if(inst.instance)
            {
                inst.originalModel->removeInstance(inst.instance);
                inst.instance = nullptr;
            }

            for(int i = 0; i < level; i++)
            {
                uvec4 u = h.toUserInfo(i, level);
                ModelInstanceRef newInstance = inst;
                newInstance.userData = u;
                
                m->add(newInstance);
            }

            m->update(true);
            m->propagateHideStatus();
        });

        // NOTIF_MESSAGE(scene.tree)

        // LOOD_calcul.stop();
        // NOTIF_MESSAGE(LOOD_calcul)

        
        // tmp_Timer.start();

        NEW_SPLIT(OTHER SYSTEMS)


        /*****
            UPDATING VISUAL FATIGUE LEVEL
        */
        System<EntityStats, StainStatus>([&](Entity &entity) {
            auto &stats = entity.comp<EntityStats>();
            entity.comp<StainStatus>().fatigue = 1.0 - stats.stamina.cur/stats.stamina.max;
        });

        // tmp_Timer.stop(); // 0.11 ms

        /*****
            Executing scripts on update
        */
        System<Script>([&](Entity &entity) {
            if (!entity.comp<Script>().isInitialized())
                entity.comp<Script>().run_OnInit(entity);

            // std::cout << entity.toStr() << "\n";

            entity.comp<Script>().run_OnUpdate(entity); 
        });

        /***** Updating animations
        *****/
        // if (!globals.simulationTime.isPaused())
        float deltaAnim = globals.simulationTime.isPaused() ? 0.f : globals.simulationTime.getDelta();
        System<SkeletonAnimationState, AnimationControllerRef>([&](Entity &entity) {
            auto &s = entity.comp<SkeletonAnimationState>();
            auto &c = entity.comp<AnimationControllerRef>();

            c->update(deltaAnim);
            c->applyKeyframes(s);
            s.skeleton->applyGraph(s);
            s.update();
        });

        // /***** SYNCHRONIZING MEG
        // *****/
        //     System<EntityGroupInfo>([&, this](Entity &entity)
        //     {
        //         ComponentModularity::synchronizeChildren(entity);
        //     });

        /***** DEMO DEPLACEMENT SYSTEM
        *****/
        System<MovementState, MovementBehaviour, state3D>([&, this](Entity &entity) {
            auto &s = entity.comp<state3D>();
            auto &ds = entity.comp<MovementState>();

            if (&entity == this->dialogueControl.interlocutor.get())
            {
                vec3 dir = GG::playerEntity->comp<state3D>().position - s.position;
                float dist = length(dir);
                s.lookDirection = ds.wantedMoveDirection = dir / dist;
                ds.speed = dist < 1.5f ? 0.f : ds.speed;
                return;
            }

            switch (entity.comp<MovementBehaviour>())
            {
            case MovementBehaviour::DEMO: {
                float time = globals.simulationTime.getElapsedTime();
                float angle =
                    PI * 2.f *
                        random01Vec2(vec2(time - mod(time, 0.5f + random01Vec2(vec2(entity.ids[ENTITY_LIST]))))) +
                    entity.ids[ENTITY_LIST];
                ds.wantedMoveDirection.x = cos(angle);
                ds.wantedMoveDirection.z = sin(angle);
                ds.speed = 1;
            }
            break;

            case MovementBehaviour::STAND_STILL:
                ds.speed = 0;
                break;

            default:
                break;
            }
        });


        /***** ATTACH THE MODEL TO THE ENTITY STATE (NEW (BETTER)) *****/

        /*
            Entities with dyamic main bodies update their model using physic interpolation
        */
        
        JoltVulpine::physicInterpolationMutex.lock();
        float physicInterpValue = clamp((JoltVulpine::physicInterpolationTick.timeSinceLastTick() * JoltVulpine::physicsTicks.freq), 0.f, 1.f);

        System<DynamicState3D, EntityModel, State3D>([&](Entity &e, DynamicState3D &ds, EntityModel &m, State3D &s)
        {
            s.position = mix(ds.last.position, ds.next.position, physicInterpValue);
            s.rotation = slerp(ds.last.rotation, ds.next.rotation, physicInterpValue);
            
            m->state.setPosition(s.position);
            m->state.setScale(s.scale);

            if(e.has<Movement>())
            {
                // vec2 dir(e.comp<Movement>().look.current.x, e.comp<Movement>().look.current.z);

                vec2 dir(e.comp<Movement>().direction.current.x, e.comp<Movement>().direction.current.z);

                vec2 lookDir(e.comp<Movement>().look.current.x, e.comp<Movement>().look.current.z);

                // dir = normalize(dir);
                lookDir = normalize(lookDir);

                dir *= sign(dot(dir, lookDir) + 0.5f);

                float angle = radians(90.f)-atan2f(dir.y, dir.x);
                quat q = vec3(0, angle, 0);


                if(e.has<ComplexMovements>() and e.comp<ComplexMovements>().climb.getCurrent())
                {   
                    auto &move = e.comp<ComplexMovements>();
                    // float smoothMovementInterp = smoothstep(0.f, 0.25f, e.comp<ComplexMovements>().climb.timeSinceGoalMet());
                    float animDur = move.climbAnimSpeed;
                    
                    bool isJump = false;

                    switch(move.climbType)
                    {
                        case ComplexMovements::ClimbTypeEnum::High :
                        case ComplexMovements::ClimbTypeEnum::Platform :
                            animDur *= 2.f;
                            break;
                        default : 
                            animDur *= 0.75f;
                        break;

                        case ComplexMovements::ClimbTypeEnum::HighJump :
                        case ComplexMovements::ClimbTypeEnum::PlatformJump :
                            isJump = true;
                            animDur *= 2.f;
                        break;
                    }
                    float animTime = (move.climb.timeSinceGoalMet() - isJump*1.f)/animDur;

                    // float posDropIn = isJump ? linearstep(-0.2f, 0.2f, animTime) : linearstep(0.0f, 0.2f, animTime);
                    float posDropIn = isJump ? smoothstep(-0.6f/animDur, -0.5f/animDur, animTime) : linearstep(0.0f, 0.2f, animTime);
                    float posDropOff = linearstep(0.5f, 0.8f, animTime);

                    // float dirDropIn = isJump ? linearstep(-0.8f/animDur, -0.55f/animDur, animTime) : linearstep(0.0f, 0.1f, animTime); 
                    float dirDropIn = isJump ? smoothstep(-0.8f/animDur, -0.2f/animDur, animTime) : linearstep(0.0f, 0.1f, animTime);                       
                    float dirDropOff = linearstep(0.65f, 0.5f, animTime);

                    if(move.climbType == ComplexMovements::ClimbTypeEnum::Low)
                    {
                        posDropIn = smoothstep(0.0f, 0.25f, animTime);
                        posDropOff = smoothstep(0.25f, 0.5f, animTime);

                        dirDropIn = smoothstep(0.0f, 0.25f, animTime);                    
                        dirDropOff = smoothstep(0.25f, 0.5f, animTime);
                    }

                    vec3 pos = mix(move.animationInitialPosition, move.closestEdge, posDropIn);
                    pos = mix(pos, move.closestSurface, posDropOff);
                    m->state.setPosition(pos);
                    
                    vec3 dir = normalize(move.closestEdgeNormal*vec3(1, dirDropOff, 1));
                    m->state.setQuaternion(
                        slerp(move.animationInitialRotation, directionToQuat(dir), dirDropIn)
                    );
                }
                else
                if(
                    e.comp<Movement>().speed.current < 0.1f
                    // or
                    // (e.has<ComplexMovements>() and (e.comp<ComplexMovements>().climb.getCurrent() or e.comp<ComplexMovements>().wallJump.getCurrent()))
                )
                {
                    // m->state.setQuaternion(q);
                }
                else
                {
                    float closenessFactor = 2.f + 10.f*(2.f - distance(angle, eulerAngles(m->state.quaternion).y)/PI);
    
                    float a = 0.5*clamp(globals.simulationTime.getDelta()*closenessFactor, 0.f, 1.f);
                    m->state.setQuaternion(slerp(m->state.quaternion, q, a));
                }
            }
            else
            {
                m->state.setQuaternion(slerp(ds.last.rotation, ds.next.rotation, physicInterpValue));
            }

            m->update();
        });
        
        JoltVulpine::physicInterpolationMutex.unlock();

        /*
            Entities with kynematic main bodies update their model using State3D
        */
        System<KynematicFlag, State3D, EntityModel>([&](Entity &e, KynematicFlag &k, State3D &s, EntityModel &m)
        {
            if(k)
            {
                m->state.setPosition(s.position).setQuaternion(s.rotation).setScale(s.scale);
                m->update();
            }
        });


        /***** LOGIC BASED SYSTEMS *****/
        System<Gauges, Movement>([&](Entity &e, Gauges &g, Movement &depl)
        {
            const float delta = globals.simulationTime.getDelta();

            // const float jogWalkFactor = linearstep(depl.walkSpeed, depl.jogSpeed, depl.speed.current);
            const float jogWalkFactor = 
                linearstep(0.f, depl.speedSteps-1.f, depl.currentSpeedStep)
                *linearstep(0.f, 0.1f, depl.speed.current)
                ;

            const float passiveStaminaRegen = 10.f;
            const float jogStaminaConsumption = mix(-passiveStaminaRegen, 5.f, jogWalkFactor);
            const float sprintStaminaConsuption = 20.f * 0.1;
            float deplStaminaConsuption = depl.grounded.get() ? delta * (depl.sprint.getCurrent() ? sprintStaminaConsuption : jogStaminaConsumption) : 0.f;

            g.fatigue += max(deplStaminaConsuption/32.f, 0.f); 

            g.stamina.max = g.fatigue.max - g.fatigue.current;
            g.stamina -= deplStaminaConsuption;
            // g.stamina += delta * passiveStaminaRegen;

            // NOTIF_MESSAGE(
            //     PRINTVAR(g.fatigue.current),
            //     PRINTVAR(g.stamina.max)
            // )

        });


        /***** ATTACH THE MODEL TO THE ENTITY STATE (OLD (CACA)) *****/

        PG::physicInterpolationMutex.lock();
        float physicInterpolationValue =
            clamp((PG::PG::physicInterpolationTick.timeSinceLastTick() * physicsTicks.freq), 0.f, 1.f);
        PG::physicInterpolationMutex.unlock();

        // tmp_Timer.start();

        System<NonStaticBodyDummyFlag, PhysicsInfos, EntityModel, state3D>
        // System<EntityModel, state3D, NonStaticBodyDummyFlag, PhysicsInfos>
        ([&, this](Entity &entity) {

            // WARNING_MESSAGE(entity.toStr());

            if(!entity.comp<PhysicsInfos>().isDYnamic) return;

            auto &s = entity.comp<state3D>();
            EntityModel &model = entity.comp<EntityModel>();

            // if (s.usequat && s.position == model->state.position && s.quaternion == model->state.quaternion)
            if (s.usequat && s.position == model->state.position && abs(dot(s.quaternion, model->state.quaternion)) > 0.99)
                return;

            // WARNING_MESSAGE(entity.toStr(), "\n", dot(s.quaternion, model->state.quaternion))


            vec3 dir = s.lookDirection;

            float physicInterpolationValue2 = entity.has<EntityStats>() and !entity.comp<EntityStats>().alive ? 1.f : physicInterpolationValue;
            // physicInterpolationValue2 = 1.f;

            if (s.usequat)
            {
                // model->state.setRotation(glm::eulerAngles(s.quaternion));
                // model->state.setQuaternion(s.quaternion);
                model->state.setQuaternion(
                    glm::eulerAngles(slerp(s._PhysicTmpQuat, s.quaternion, physicInterpolationValue2)));
            }
            else if (dir.x != 0.f || dir.z != 0.f)
            {
                auto n = entity.comp<AnimationControllerInfos>().c_str();
                const bool isSwordAndShield = !strcmp(n, "(Human) Sword And Shield ");
                if(isSwordAndShield)
                {
                    dir = normalize(dir - 0.25f*cross(dir, vec3(0, 1, 0)));
                }


                quat wantQuat = quatLookAt(normalize(dir * vec3(-1, 0, -1)), vec3(0, 1, 0));
                quat currQuat = quat(model->state.rotation);
                float a = min(1.f, globals.simulationTime.getDelta() * 5.f);
                
                quat resQuat = slerp(currQuat, wantQuat, a);
                
                model->state.setRotation(glm::eulerAngles(resQuat));
            }

            // model->state.setPosition(s.position);

            if (s._PhysicTmpPos == vec3(UNINITIALIZED_FLOAT))
                model->state.setPosition(s.position);
            else
                model->state.setPosition(mix(s._PhysicTmpPos, s.position, physicInterpolationValue2));

            if (GG::playerEntity && &entity == GG::playerEntity.get() && globals._currentController != &this->spectator)
            {
                // vec3 pos = this->playerControl.cameraShiftPos;

                model->state.update();
                // model->state.setPosition(s.position);
                model->state.setPosition(mix(s._PhysicTmpPos, s.position, physicInterpolationValue2));

                auto &s = entity.comp<SkeletonAnimationState>();

                const int headBone = 18;
                vec4 animPos = s[headBone] * inverse(s.skeleton->at(headBone).t) * vec4(0, 0, 0, 1);

                // animPos += vec4(0, 0, -1, 0);

                this->camera.setPosition(vec3(model->state.modelMatrix * animPos) + vec3(0, 0.2, 0));
            }
        });

        // tmp_Timer.stop(); // 0.5 ms

        /***** UPDATING PHYSICS HELPER *****/
#ifdef SANCTIA_DEBUG_PHYSIC_HELPER
        System<PhysicsHelpers, RigidBody, state3D>([&, this](Entity &entity) {
            auto &model = entity.comp<PhysicsHelpers>();
            auto &s = entity.comp<state3D>();

            if (!s.physicActivated)
            {
                // model->state.hide = ModelStateHideStatus::HIDE;
                /* clangy but works for debug models */
                model->state.setPosition(vec3(-1e9));
            }
            else
            {
                model->state.hide = ModelStatus::SHOW;

                switch (entity.comp<RigidBody>()->getType())
                {
                case rp3d::BodyType::DYNAMIC:
                    model->state.setPosition(mix(s._PhysicTmpPos, s.position, physicInterpolationValue));
                    model->state.setQuaternion(
                        glm::eulerAngles(slerp(s._PhysicTmpQuat, s.quaternion, physicInterpolationValue)));

                    break;

                default:
                    model->state.setPosition(s.position);
                    model->state.setQuaternion(s.quaternion);
                    break;
                }
            }
        });
#endif

        /***** UPDATING ENTITY STATS *****/
        System<EntityStats>([](Entity &entity) {
            /* TODO : move entity despawn code elswhere*/
            // void *ptr = &entity;
            // if(!entity.comp<EntityStats>().alive)
            // {
            //     GG::entities.erase(
            //         std::remove_if(
            //         GG::entities.begin(),
            //         GG::entities.end(),
            //         [ptr](EntityRef &e){return e.get() == ptr;}
            //     ), GG::entities.end());
            // }

            auto &stats = entity.comp<EntityStats>();
            stats.adrenaline.cur = clamp(
                stats.adrenaline.cur - sign(stats.adrenaline.cur)*75*globals.simulationTime.getDelta(),
                stats.adrenaline.min,
                stats.adrenaline.max
            );
            if(abs(stats.adrenaline.cur) < 1)
                stats.adrenaline.cur = 0;

            float runningMod = 0;
            
            if(entity.has<MovementState>())
            {
                runningMod = 20*smoothstep(
                    entity.comp<MovementState>().walkSpeed,
                    entity.comp<MovementState>().sprintSpeed,
                    entity.comp<MovementState>().speed
                );
            }

            float adrenalineMod = 0.5*250.f*stats.adrenaline.cur/stats.adrenaline.max;
            adrenalineMod = max(adrenalineMod, 0.f);
            // adrenalineMod = 0.f;

            stats.stamina.cur = clamp(
                stats.stamina.cur + globals.simulationTime.getDelta()*(10 - runningMod + adrenalineMod),
                stats.stamina.min,
                stats.stamina.max
            );

            
            // Kill unalive entity
            if (!entity.comp<EntityStats>().alive)
            {
                // if(entity.has<Items>())
                // {
                //     entity.comp<Items>().unequip(
                //         entity,
                //         WEAPON_SLOT
                //     );
                // }

                // physicsMutex.lock();

                if(
                    entity.has<RigidBody>() 
                    && (!entity.has<MovementState>() || entity.comp<MovementState>().grounded)
                    // && entity.comp<RigidBody>()->getLinearVelocity().y == 0.f 
                )
                {
                    entity.remove<RigidBody>();
                }


                // physicsMutex.unlock();

                entity.remove<MovementBehaviour>();
                entity.comp<ActionState>().lockType = ActionState::LockedMovement::SPEED_ONLY;
                entity.comp<ActionState>().lockedMaxSpeed = 0;
                entity.comp<MovementState>().speed = 0;
                entity.remove<AgentState>();
            }


        });

        NEW_SPLIT(ENTITY GARBAGE)

        // tmp_Timer.start();
        GG::ManageEntityGarbage();
        // tmp_Timer.stop(); // 0.4ms

        // tmp_Timer.start();
        if(GlobalComponentToggler<PhysicsHelpers>::needUpdate() || GlobalComponentToggler<InfosStatsHelpers>::needUpdate())
        {
            physicsMutex.lock();
            GlobalComponentToggler<PhysicsHelpers>::updateALL();
            GlobalComponentToggler<InfosStatsHelpers>::updateALL();
            physicsMutex.unlock();
        }
        
        // if(GlobalComponentToggler<LevelOfDetailsInfos>::needUpdate())
        // {
        //     GlobalComponentToggler<LevelOfDetailsInfos>::updateALL();
        // }
        // tmp_Timer.stop(); // 0.0ms
        
        NEW_SPLIT(SCENE UPDATE)

        scene2D.updateAllObjects();

        // static NAMED_TIMER(scene_update)
        // scene_update.start();

        scene.updateAllObjects();

        // scene_update.stop(); // 0.03 ms
        // NOTIF_MESSAGE(scene_update)

        NEW_SPLIT(FINAL SYSTEMS)

        /***** Items follow the skeleton
        *****/
        System<Items, SkeletonAnimationState, EntityModel>([](Entity &entity) {
            auto &it = entity.comp<Items>();
            auto &sa = entity.comp<SkeletonAnimationState>();
            auto &m = entity.comp<EntityModel>()->state.modelMatrix;

            for (auto &i : it.equipped)
                if (i.item.get())
                {
                    mat4 &t = i.item->comp<ItemTransform>().mat;
                    t = m * sa[i.id] * inverse(sa.skeleton->at(i.id).t);

                    if (i.item->has<EntityModel>())
                    {
                        auto &model = i.item->comp<EntityModel>();

                        model->state.modelMatrix = t;

                        model->update(true);

                        t = model->getChildren()[0]->state.modelMatrix;
                    }

                    auto &is = i.item->comp<state3D>();
                    is.quaternion = quat(t);
                    // is.position = vec3(t[0].w, t[1].w, t[2].w);
                    is.position = vec3(t[3]);
                    is.usequat = true;
                }
            
            if(entity.has<AnimationControllerInfos>())
            {
                auto n = entity.comp<AnimationControllerInfos>().c_str();
                auto &i = it.equipped[WEAPON_SLOT];
                auto &i2 = it.equipped[SECOND_HAND_SLOT];
                
                const bool is2HSword = !strcmp(n, "(Human) 2H Sword ");
                const bool isSwordAndShield = !strcmp(n, "(Human) Sword And Shield ");
                // const bool isSwordAndShield = false;

                // NOTIF_MESSAGE(isSwordAndShield << "\t" << is2HSword)

                /*
                    Special rule for 2H weapon that need to be attached depending on both hands
                */
                if(i.item && is2HSword)
                {
                    
                    std::vector<std::string> affectedBones = {
                            "Hand",
                            "HandThumb2",
                            "HandIndex2",
                            "HandMiddle2",
                            "HandRing2",
                            "HandPinky2"
                        };

                    vec3 pl(0);
                    vec3 pr(0);
                    float cnt = 0;
                    for(auto &i : affectedBones)
                    {
                        int idl = 0, idr = 0;
                        idl = sa.skeleton->boneNamesMap["Left" + i];
                        idr = sa.skeleton->boneNamesMap["Right" + i];

                        mat4 tl = m * sa[idl] * inverse(sa.skeleton->at(idl).t);
                        mat4 tr = m * sa[idr] * inverse(sa.skeleton->at(idr).t);

                        pl += vec3(tl * vec4(0, 0, 0, 1));
                        pr += vec3(tr * vec4(0, 0, 0, 1));
                        cnt ++;
                    }
                    pl /= cnt;
                    pr /= cnt;

                    auto &is = i.item->comp<state3D>();

                    // int iHand = sa.skeleton->boneNamesMap["RightHand"];
                    // mat4 tHand = m * sa[iHand] * inverse(sa.skeleton->at(iHand).t);

                    
                    quat frontFix = angleAxis(radians(180.f), normalize(vec3(1, 0, 0))) * angleAxis(radians(45.f), normalize(vec3(0, 0, 1)));
                    vec3 u = normalize(vec3(0, 1, 0));
                    vec3 dir = normalize(pr-pl);
                    float a = abs(dot(u, dir));
                    u = normalize(mix(u, normalize(vec3(1, 0, 0)), max(0.f, (a-0.9f)*10.f)));
                    vec3 s = normalize(cross(u, dir));
                    vec3 r = cross(dir, s);
                    is.quaternion = quat(mat3(s, r, dir)) * frontFix;
                    is.position = pr + dir*0.2f;
                    is.usequat = true;


                    if (i.item->has<EntityModel>())
                    {
                        auto &model = i.item->comp<EntityModel>();
                        model->state.setQuaternion(is.quaternion);
                        model->state.setPosition(is.position);
                        model->update(true);
                    }
                }
                if(i.item and isSwordAndShield)
                {
                    std::vector<std::string> affectedBones = {
                            "RightHand",
                            "RightHandThumb2",
                            "RightHandIndex2",
                            "RightHandMiddle2",
                            "RightHandRing2",
                            "RightHandPinky2"
                        };

                    // vec3 p(0);
                    // vec3 d(0);
                    // float cnt = 0;
                    // for(auto &i : affectedBones)
                    // {
                    //     int id = sa.skeleton->boneNamesMap[i];
                    //     mat4 t = m * sa[id] * inverse(sa.skeleton->at(id).t);
                    //     p += vec3(t * vec4(0, 0, 0, 1));
                    //     d += vec3(t * vec4(1, 0, 0, 0));
                    //     cnt ++;
                    // }
                    // p /= cnt;
                    // d = normalize(d/cnt);
                    
                    // auto &is = i.item->comp<state3D>();

                    // quat frontFix = angleAxis(radians(180.f), normalize(vec3(1, 0, 0))) * angleAxis(radians(45.f), normalize(vec3(0, 0, 1)));
                    // vec3 u = normalize(vec3(0, 0, 1));
                    // vec3 dir = d;
                    // float a = abs(dot(u, dir));
                    // u = normalize(mix(u, normalize(vec3(1, 0, 0)), max(0.f, (a-0.9f)*10.f)));
                    // vec3 s = normalize(cross(u, dir));
                    // vec3 r = cross(dir, s);
                    // is.quaternion = quat(mat3(s, r, dir)) * frontFix;
                    // // is.quaternion = angleAxis(radians(90.f), axis(is.quaternion));
                    // // NOTIF_MESSAGE(angle(is.quaternion))
                    // is.position = p + dir*0.45f;
                    // is.usequat = true;



                    vec3 p(0);
                    vec3 d(0);
                    vec3 lastp(0);
                    float cnt = 0;
                    for(auto &i : affectedBones)
                    {
                        int id = sa.skeleton->boneNamesMap[i];
                        mat4 t = m * sa[id] * inverse(sa.skeleton->at(id).t);
                        p += vec3(t * vec4(0, 0, 0, 1));
                        d += vec3(t * vec4(1, 0, 0, 0));
                        cnt ++;
                    }
                    
                    p /= cnt;
                    d = normalize(d/cnt);

                    
                    auto &is = i.item->comp<state3D>();
                    is.quaternion = quatLookAt(-d, vec3(0, 1, 0));
                    is.position = p;
                    is.usequat = true;




                    if (i.item->has<EntityModel>())
                    {
                        auto &model = i.item->comp<EntityModel>();
                        model->state.setQuaternion(is.quaternion);
                        model->state.setPosition(is.position);
                        model->update(true);
                    }
                }
                if(i2.item and isSwordAndShield)
                {
                    std::vector<std::string> affectedBones = {
                            "LeftHand",
                            "LeftHandThumb2",
                            "LeftHandIndex2",
                            "LeftHandMiddle2",
                            "LeftHandRing2",
                            "LeftHandPinky2"
                        };

                    vec3 p(0);
                    vec3 d(0);
                    vec3 lastp(0);
                    float cnt = 0;
                    for(auto &i : affectedBones)
                    {
                        int id = sa.skeleton->boneNamesMap[i];
                        mat4 t = m * sa[id] * inverse(sa.skeleton->at(id).t);
                        p += vec3(t * vec4(0, 0, 0, 1));
                        d += vec3(t * vec4(1, 0, 0, 0));
                        cnt ++;
                    }
                    
                    p /= cnt;
                    d = normalize(d/cnt);
                    
                    mat4 t = m * sa[0] * inverse(sa.skeleton->at(0).t);
                    vec3 ptmp = vec3(t * vec4(0, 0, 0, 1));
                    vec3 wf = normalize(ptmp-p);
                    wf = normalize(wf * vec3(1, 0, 1));
                    
                    auto &is = i2.item->comp<state3D>();
                    is.quaternion = quatLookAt(wf, -d);
                    is.position = p + d*0.f;
                    is.usequat = true;

                    if (i2.item->has<EntityModel>())
                    {
                        auto &model = i2.item->comp<EntityModel>();
                        model->state.setQuaternion(is.quaternion);
                        model->state.setPosition(is.position);
                        model->update(true);
                    }
                }
            }
        });

        
        // system("clear"); 
        // NOTIF_MESSAGE(tmp_Timer.getLastAvg())
        
        
        
        // systemTimer.stop();
        // NOTIF_MESSAGE(systemTimer.getLastAvg().count())

        // float sum = 0.f;





        // std::cout << TERMINAL_TIMER << "SUM : " << sum << "\n" << TERMINAL_RESET;

        // std::cout << MAX_COMP << "\n";

       
        System<AudioScatterer, AudioPlayer>([](Entity& entity, AudioScatterer& scatterer, AudioPlayer& audioPlayer)
        {
            float time = globals.appTime.getElapsedTime();
            if (time < scatterer._lastPlayTime + scatterer._timeBeforeNextPlay) 
                return;

            scatterer._lastPlayTime = time;
            auto dist = std::normal_distribution<float>(scatterer.meanTime, scatterer.stddev);
            scatterer._timeBeforeNextPlay = dist(AudioScatterer::generator);

            if (scatterer.clips.size() == 0)
            {
                WARNING_MESSAGE("AudioScatterer tried to play sound clip but has no clips! consider adding one");
                return;
            }

            auto dist_clip = std::uniform_int_distribution<size_t>(0, scatterer.clips.size() - 1);
            std::string& clipName = scatterer.clips[dist_clip(AudioScatterer::generator)];

            vec3 randomPoint = vec3(0);

            constexpr int max_tries = 100; // reduce if lag spike
            vec3 box_min = scatterer.posOffset - scatterer.halfExtents;
            vec3 box_max = scatterer.posOffset + scatterer.halfExtents;

            float distance_squared = scatterer.maxDistanceFromPlayer * scatterer.maxDistanceFromPlayer;

            
            bool hasPlayerEntity = false;
            vec3 playerPoint;
            if (GG::playerEntity != nullptr && entity.has<state3D>())
            {
                hasPlayerEntity = true;
                playerPoint = GG::playerEntity->comp<state3D>().position - entity.comp<state3D>().position;
            }

            if (scatterer.restrictToDistanceFromPlayer && hasPlayerEntity)
            {
                vec3 sphere_min = playerPoint - scatterer.maxDistanceFromPlayer;
                vec3 sphere_max = playerPoint + scatterer.maxDistanceFromPlayer;

                box_min = max(box_min, sphere_min);
                box_max = min(box_max, sphere_max);


                if (
                       box_min.x > box_max.x
                    || box_min.y > box_max.y
                    || box_min.z > box_max.z
                )
                {
                    // no intersection between the bounding box and the sphere
                    return;
                }
            }
            
            for (int i = 0; i < max_tries; i++)
            {
                vec3 p = glm::linearRand(box_min, box_max);
                // DEBUG_MESSAGE("p: ", p);

                if (
                    scatterer.restrictToDistanceFromPlayer &&
                    hasPlayerEntity &&
                    distance2(playerPoint, p) > distance_squared
                ) continue;

                randomPoint = p;
                break;
            }

            AudioClipSettings settings = scatterer.defaultClipSettings;
            settings.position = randomPoint;
            settings.clipName = clipName.c_str();
            audioPlayer.Play(settings);
        });

        System<FootstepsManager, MovementState, AudioPlayer>([](Entity& entity, FootstepsManager& fs, MovementState& ms, AudioPlayer& ap)
        {
            // if we just landed (and had enough air time, move the step cycle close to a step point to produce a step)
            // disabled for now since it didn't quite work 
            // if (ms.justLanded && ms.lastGroundedTime + 0.1 > globals.simulationTime.getElapsedTime())
            // {
            //     fs._stepCycle = 0.20;
            // }

            if (!ms.grounded)
            {
                // DEBUG_MESSAGE("Not walking")
                fs._stepCycle = 0;
                return;
            }

            vec3 vel = ms.deplacementDirection * ms.speed;
            float xzSpeed = vel.x * vel.x + vel.z * vel.z;

            if (length(ms.wantedMoveDirection) < 0.0001f && xzSpeed < 0.2f)
            {
                // DEBUG_MESSAGE("length(ms.wantedMoveDirection): ", length(ms.wantedMoveDirection), " xzSpeed: ", xzSpeed)
                fs._stepCycle = 0;
                return;
            }

            // controls the time between steps.
            // nonlinear scaling, linear 0-1 when 0 > speed > walk speed,
            // linear 1-1.5 when walk speed >= speed > sprint speed
            float speedFact = ms.speed < ms.walkSpeed ? ms.speed / ms.walkSpeed : 1.0f + (ms.speed - ms.walkSpeed) / (ms.sprintSpeed - ms.walkSpeed);
            // DEBUG_PRINT_VARIABLES(speedFact, ms.speed)

            // change this if you want the steps to generally go faster or slower
            constexpr float globalStepSpeedModifier = .8f;
            speedFact *= globalStepSpeedModifier;

            float oldCycle = fs._stepCycle;
            fs._stepCycle = mod(fs._stepCycle + speedFact * globals.appTime.getDelta(), 1.0f);

            uint8_t stepCycleInt = (uint8_t)(fs._stepCycle * 255.0f);
            uint8_t oldStepCycleInt = (uint8_t)(oldCycle * 255.0f);


            // brancheless edge detection of the 0.25 and 0.75 boundary
            // stolen from the Q3 arena source code :3
            if ((((oldStepCycleInt + 64) ^ (stepCycleInt + 64)) & 128) != 0)
            {
                fs.Play(ap);
            }
        });

        System<AudioPlayer>([](Entity& entity, AudioPlayer& player)
        {
            for (size_t c = 0; c < player.clipCount; c++)
            {
                AudioClip& clip = player.clips[c];
                clip.source.updateState();
                if (clip.source.getState() == AL_STOPPED)
                {
                    // I hecking love swap-and-pop <3
                    player.clips[c].source.destroy();
                    if (player.clipCount - 1 > 0)
                    {
                        player.clips[c] = player.clips[player.clipCount - 1];
                    }
                    player.clips[player.clipCount - 1] = AudioClip();
                    player.clipCount--;
                    c--;
                    continue;
                }


                vec3 playPosition;
                if (clip.info.usePosition)
                {
                    clip.source.setRelativeToListener(false);
                    if (clip.info.positionInEntityReferential && entity.has<state3D>())
                    {
                        const vec3& pos = entity.comp<state3D>().position;
                        const quat& rot = entity.comp<state3D>().usequat ? entity.comp<state3D>().quaternion : quatLookAt(entity.comp<state3D>().lookDirection, vec3(0, 1, 0)); 
                        
                        playPosition = pos + rot * clip.info.position;
                    }
                    else
                    {
                        playPosition = clip.info.position;
                    }
                }
                else 
                {
                    clip.source.setRelativeToListener(true);
                    playPosition = vec3(0.0f);
                }

                vec3 vel = clip.info.velocity; // default value if `updateVelocityBasedOnRigidbody` is false or the entity lacks a rigidbody
                if (clip.info.updateVelocityBasedOnRigidbody && entity.has<RigidBody>())
                {
                    RigidBody rb = entity.comp<RigidBody>();
                    vel = PG::toglm(rb->getLinearVelocity());
                }

                clip.source.loop(clip.info.loop);
                // DEBUG_MESSAGE("playPosition: ", playPosition);
                if (GG::draw != nullptr)
                {
                    GG::draw->drawSphere(playPosition, 0.1f);
                }
                clip.source.setPosition(vec3(-playPosition.x, playPosition.y, -playPosition.z));
                clip.source.setVelocity(vel);
                clip.source.setGain(clip.info.gain);
                clip.source.setPitch(clip.info.pitch);
            }
        });

        System<MovementState>([](Entity& entity, MovementState& ms)
        {
            ms.justLanded = false;
        });

        systemsPreciseTimerMutex.lock();
        /* Updating all systems timer */
        for(auto &i : systemsPreciseTimer)
        {
            i.second.stop();
        }
        systemsPreciseTimerMutex.unlock();

        NEW_SPLIT(GPU WAIT)

        /* Main loop End */
        mainloopEndRoutine();

        // splits.back().stop();
        // std::string results;
        // float sum = 0;
        // for(auto &i : splits)
        //     sum += i.getDeltaMS();
        // for(auto &i : splits)
        // {
        //     results += "\n\t" + i.name + "\n\t\t: " + std::to_string(i.getDeltaMS());
        //     results += "\n\t\t: " + std::to_string(roundf(100.f*i.getDeltaMS()/sum)) + "%";
        // }
        // NOTIF_MESSAGE(results)
    }

    GrassGenerator::clear();

    Settings::bloomEnabled = paintShaderPass.enableBloom;
    Settings::ssaoEnabled = paintShaderPass.enableAO;
    Settings::renderScale = globals.renderScale();
    Settings::lastOpenedApp = SubApps::getActiveAppName();
    Settings::devMode = editorModeEnable;
    Settings::fullscreen = isFullScreen;

    // save settings to file
    Settings::save();

    VulpineNav::NavServer::Shutdown();
    VulpineNav::NavMesh::Shutdown();
    physicsThreads.join();
    physicsThreads2 = std::jthread();
    
    cursorHelp = 
    gameScreenWidget = 
    GlobalInfosTitleTab = 
    GlobalInfosSubTab =
    SubApps::GlobalInfosTitleTab =
    SubApps::GlobalInfosSubTab = 
    EDITOR::MENUS::GameScreen =
    EDITOR::MENUS::AppChoice =
    EDITOR::MENUS::AppControl=
    EDITOR::MENUS::AppMenu =
    EDITOR::MENUS::GlobalControl =
    EDITOR::MENUS::GlobalInfos = EntityRef();
    GG::entities.clear();
    PG::common.destroyPhysicsWorld(PG::world);


    // Prevent crashed from LuaState being destroyed before scripts
    Loader<ScriptInstance>::loadedAssets.clear(); 

    System<AudioPlayer>([](Entity& entity)
    {
        AudioPlayer& player = entity.comp<AudioPlayer>();
        for (size_t c = 0; c < player.clipCount; c++)
        {
            AudioClip& clip = player.clips[c];
            clip.source.destroy();
        }
    });

    Loader<AudioFile>::loadingInfos.clear(); 
    Loader<AudioFile>::loadedAssets.clear(); 

    Loader<ObjectGroup>::loadedAssets.clear();
    Loader<InstancedModelRef>::loadedAssets.clear();

    Loader<AnimationRef>::loadedAssets.clear();
    Loader<AnimationRef>::loadingInfos.clear();


    // for(auto i : Loader<InstancedModelRef>::loadedAssets)
    // {
    //     i.second->~InstancedMeshModel3D();
    // }
    

    // for(auto i : Loader<ObjectGroup>::loadedAssets)
    // {
    //     // i.second.~ObjectGroup();
    //     i.second.getInstances().clear();
    //     i.second.getChildren().clear();
    //     i.second.getMeshes().clear();
    //     i.second.getLights().clear();
    // }
}


