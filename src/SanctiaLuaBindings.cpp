
#include <SanctiaEntity.hpp>


#include <Scripting/LuaBindings.hpp>
#include <SanctiaLuaBindings.hpp>

#include <GameGlobals.hpp>

#include "Subapps.hpp"
#include <glm/common.hpp>
// #include <sol/property.hpp>
// #include <sol/types.hpp>
#include <sol/sol.hpp>

#include <Scripting/LuaBindingUtils.hpp>


#include <JoltIntegration/PhysicsCommons.hpp>


#undef CURRENT_CLASS_BINDING

#define VBIND_ADD_ENTITY_COMPONENT(type) \
    VBIND_ADD_METHOD_ALIAS(type, comp<type>, ()) \
    VBIND_ADD_METHOD_ALIAS(has_##type, has<type>, ()) \
    VBIND_ADD_METHOD_ALIAS(set_##type, set<type>, ()) \
    VBIND_ADD_METHOD_ALIAS(remove_##type, remove<type>, ()) \
    VBIND_ADD_METHOD_ALIAS(system_##type, LuaSystem<type>, ())

#define VBIND_ADD_ENTITY_COMPONENTS(...) MAPGEN_FOR_EACH(VBIND_ADD_ENTITY_COMPONENT, __VA_ARGS__)

std::string to_string(const SoftGoal<vec3> &s)
{
    return "";
}

bool operator<=(const EntityModel & a, const EntityModel &b)
{
    return false;
}

// template<>
// bool sol::meta::supports_op_less<EntityModel>::value {false};

void VulpineLuaBindings::Entities(sol::state &lua)
{
    VBIND_INIT_HEADER_CATEGORY("ENGINE ENTITY COMPMONENT")
    VBIND_CLASS_DECLARE_ALIAS(std::shared_ptr<Entity>, Entity)
    VBIND_CLASS_DECLARE_ALIAS(decltype(Entity::ids), integer[])
    VBIND_CLASS_DECLARE(Entity)
    VBIND_CLASS_DECLARE(EntityInfos)
    VBIND_CLASS_DECLARE(EntityGroupInfo)
    VBIND_CLASS_DECLARE(WidgetBackground)
    VBIND_CLASS_DECLARE(WidgetBox)
    VBIND_CLASS_DECLARE(WidgetButton)
    VBIND_CLASS_DECLARE(WidgetSprite)
    VBIND_CLASS_DECLARE(WidgetState)
    VBIND_CLASS_DECLARE(WidgetStyle)
    VBIND_CLASS_DECLARE(WidgetText)

    #undef CURRENT_CLASS_BINDING
    // MARK: Components
    #define CURRENT_CLASS_BINDING EntityInfos
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(name)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING


    #define CURRENT_CLASS_BINDING EntityGroupInfo
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(parent, markedForCreation, markedForDeletion)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING


    VBIND_CLASS_DECLARE_ALIAS(WidgetBox::Type, WidgetBoxType)
    VBIND_ADD_ENUM("WidgetBoxType",
        ("FOLLOW_PARENT_BOX", WidgetBox::Type::FOLLOW_PARENT_BOX),
        ("FOLLOW_SIBLINGS_BOX", WidgetBox::Type::FOLLOW_SIBLINGS_BOX)
    );

    #define CURRENT_CLASS_BINDING WidgetBox
    {
        VBIND_CREATE_CLASS
        VBIND_ADD_CONSTRUCTORS(((vec2, vec2, WidgetBox::Type)), ())
        VBIND_ADD_MEMBERS(
            min,
            max,
            initMin,
            initMax,
            childrenMin,
            childrenMax,
            displayMin,
            displayMax,
            lastMin,
            lastMax,
            displayRangeMin,
            displayRangeMax,
            depth,
            lastChangeTime,
            synchCounter,
            useClassicInterpolation,
            isUnderCursor,
            areChildrenUnderCurosor,
            scrollOffset,
            type
        )
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    #define CURRENT_CLASS_BINDING WidgetBackground
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    VBIND_CLASS_DECLARE_ALIAS(WidgetButton::Type, WidgetButtonType)
    VBIND_ADD_ENUM(
        "WidgetButtonType",
        ("HIDE_SHOW_TRIGGER", WidgetButton::HIDE_SHOW_TRIGGER),
        ("HIDE_SHOW_TRIGGER_INDIRECT", WidgetButton::HIDE_SHOW_TRIGGER_INDIRECT),
        ("CHECKBOX", WidgetButton::CHECKBOX),
        ("TEXT_INPUT", WidgetButton::TEXT_INPUT),
        ("SLIDER", WidgetButton::SLIDER),
        ("SLIDER_2D", WidgetButton::SLIDER_2D)
    )

    #define CURRENT_CLASS_BINDING WidgetButton
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS(((WidgetButton::Type)), ())
        VBIND_ADD_MEMBERS(
            type, cur, cur2, min, max, padding, usr
        )
        VBIND_ADD_METHODS(
            setcur, setcur2, setmin, setmax, setpadding, setusr
        )
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    #define CURRENT_CLASS_BINDING WidgetSprite
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS(((std::string)), (("spriteName")))
        VBIND_ADD_MEMBERS(name)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    #define CURRENT_CLASS_BINDING WidgetState
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(
            upToDate,
            status,
            statusToPropagate,
            updateCounter
        )
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    VBIND_CLASS_DECLARE(UiTileType)
    VBIND_ADD_ENUM(
        "UiTileType",
        ("SQUARE", UiTileType::SQUARE),
        ("SQUARE_ROUNDED", UiTileType::SQUARE_ROUNDED),
        ("CIRCLE", UiTileType::CIRCLE),
        ("SATURATION_VALUE_PICKER", UiTileType::SATURATION_VALUE_PICKER),
        ("HUE_PICKER", UiTileType::HUE_PICKER),
        ("ATMOSPHERE_VIEWER", UiTileType::ATMOSPHERE_VIEWER)
    )

    #define CURRENT_CLASS_BINDING WidgetStyle
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(
            textColor1,
            textColor2,
            backgroundColor1,
            backgroundColor2,
            backGroundStyle,
            automaticTabbing,
            spriteScale,
            useInternalSpacing,
            spritePosition,
            useAltBackgroundColor,
            useAltTextColor
        )
        VBIND_ADD_METHODS(
            settextColor1,
            settextColor2,
            setbackgroundColor1,
            setbackgroundColor2,
            setbackGroundStyle,
            setautomaticTabbing,
            setspriteScale,
            setuseInternalSpacing,
            setspritePosition
        )
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING
 
    VBIND_CLASS_DECLARE(StringAlignment)
    VBIND_ADD_ENUM(
        "StringAlignment",
        ("TO_LEFT", StringAlignment::TO_LEFT),
        ("CENTERED", StringAlignment::CENTERED)
    )

    #define CURRENT_CLASS_BINDING WidgetText
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(
            align
        )
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

// MARK: Entity file IO
    {
        lua.set_function(
            "entityWriteToFile",
            [](const Entity& entity, const char* filename)
            {
                // TODO: improve this with asset checking
                VulpineTextOutputRef out(new VulpineTextOutput());
                // std::cout << "Writing entity to " << filename << "\n";
                EntityRef e = std::make_shared<Entity>(entity);
                DataLoader<EntityRef>::write(e, out);
                out->saveAs(filename);
            }
        );

        luaHeader   << "---@return nil\n" 
                    <<"---@param entity Entity\n"
                    <<"---@param path string\n"
                    <<"function entityWriteToFile(entity, path) end\n";

        lua.set_function(
            "entityReadFromFile",
            [](const char* asset_name, Entity& parent) -> Entity&
            {
                auto info = Loader<EntityRef>::loadingInfos.find(asset_name);
                if (info == Loader<EntityRef>::loadingInfos.end()) {
                    FILE_ERROR_MESSAGE(asset_name, "Entity not found in asset manager");
                    throw std::runtime_error(std::string("Could not find asset with name ") + asset_name);
                }

                std::string filename = info->second->buff->getSource();
                VulpineTextBuffRef in(new VulpineTextBuff(filename.c_str()));
                EntityRef e = DataLoader<EntityRef>::read(in);

                if(!e)
                    throw std::runtime_error("Could not read entity from file");
                
                ComponentModularity::addChild(parent, e);
                return *e;
            }
        );

        luaHeader   << "---@return Entity\n" 
                    << "---@param asset_name string\n"
                    << "---@param parent Entity\n"
                    << "function entityReadFromFile(asset_name, parent) end\n";
    }

// Mark : Compnenet Type 3D

    // VBIND_CLASS_DECLARE(ComplexMovements)
    // VBIND_CLASS_DECLARE(Gauges)
    // VBIND_CLASS_DECLARE(Actions)
    
    
    
    
    VBIND_CLASS_DECLARE(State3D)
    #define CURRENT_CLASS_BINDING State3D
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(position, rotation, scale, isActive)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    VBIND_CLASS_DECLARE(DynamicState3D)
    #define CURRENT_CLASS_BINDING DynamicState3D
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(last, next)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    VBIND_CLASS_DECLARE_ALIAS(HierarchyState3D::SynchType, "HS3D_SynchType")
    VBIND_ADD_ENUM(
        "HS3D_SynchType",
        ("NOTHING",         HierarchyState3D::NOTHING       ),
        ("POS_ONLY",        HierarchyState3D::POS_ONLY      ),
        ("ROT_ONLY",        HierarchyState3D::ROT_ONLY      ),
        ("POS_AND_ROT",     HierarchyState3D::POS_AND_ROT   ),
        ("SCALE_ONLY",      HierarchyState3D::SCALE_ONLY    ),
        ("SCALE_AND_POS",   HierarchyState3D::SCALE_AND_POS ),
        ("SCALE_AND_ROT",   HierarchyState3D::SCALE_AND_ROT ),
        ("ALL",             HierarchyState3D::ALL           ),
    )

    VBIND_CLASS_DECLARE(HierarchyState3D)
    #define CURRENT_CLASS_BINDING HierarchyState3D
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(position, rotation, scale, isActive)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    VBIND_CLASS_DECLARE_ALIAS(SoftGoal<vec3>, SoftGoal_vec3)
    #define CURRENT_CLASS_BINDING SoftGoal<vec3>
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(current, goal)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    VBIND_CLASS_DECLARE_ALIAS(SoftGoal<float>, SoftGoal_number)
    #define CURRENT_CLASS_BINDING SoftGoal<float>
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(current, goal)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    VBIND_CLASS_DECLARE_ALIAS(TimedValue<bool>, TimedValue_boolean)
    #define CURRENT_CLASS_BINDING TimedValue<bool>
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS(((const bool &)), (("default")))
        VBIND_ADD_METHODS(get, set, timeSinceChange, previousTimeSinceChange)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    VBIND_CLASS_DECLARE_ALIAS(HardGoal<bool>, HardGoal_boolean)
    #define CURRENT_CLASS_BINDING HardGoal<bool>
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS(((const bool &)), (("default")))
        VBIND_ADD_METHODS(setGoal, acceptGoal, overrideCurrent, timeSinceGoalChange, timeSinceGoalMet, isGoalMet, getGoal, getCurrent)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    VBIND_CLASS_DECLARE(Movement)
    #define CURRENT_CLASS_BINDING Movement
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(look, direction, speed, grounded, walkSpeed, jogSpeed, sprintSpeed, speedSteps, currentSpeedStep, sprint, groundNormal)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    VBIND_CLASS_DECLARE(ComplexMovements)
    #define CURRENT_CLASS_BINDING ComplexMovements
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(closestSurface, closestWall, closestEdge, animationInitialPosition, lastWallJumpDirection, climb, jump, wallJump)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

}


void SanctiaLuaBindings::bindAll(sol::state &lua)
{
    VulpineLuaBindings::bindAll(lua);
    Entities(lua);
    Utils(lua);
    Globals(lua);

    std::fstream f("data/header.lua", std::ios::out);
    f << luaHeader.str();
    f.close();
}

void SanctiaLuaBindings::Entities(sol::state& lua)
{
    VBIND_INIT_HEADER_CATEGORY("GAME ENTITY")

    VBIND_CLASS_DECLARE_ALIAS(std::string_view, string)

    VBIND_CLASS_DECLARE_ALIAS(std::vector<std::string>, string[])
    VBIND_CLASS_DECLARE_ALIAS(std::vector<Entity>, Entity[])

    VBIND_CLASS_DECLARE(Entity)
    VBIND_CLASS_DECLARE(state3D)
    VBIND_CLASS_DECLARE(MovementState)
    VBIND_CLASS_DECLARE(ActionState)
    VBIND_CLASS_DECLARE(EntityStats)
    VBIND_CLASS_DECLARE(AgentState)
    VBIND_CLASS_DECLARE(Target)
    VBIND_CLASS_DECLARE(MovementState)
    VBIND_CLASS_DECLARE(statBar)
    VBIND_CLASS_DECLARE(Faction)
    VBIND_CLASS_DECLARE(StainStatus)
    VBIND_CLASS_DECLARE(ItemInfos)
    VBIND_CLASS_DECLARE(AgentProfile)
    VBIND_CLASS_DECLARE(Items)

    #define CURRENT_CLASS_BINDING state3D
    {
        VBIND_CREATE_CLASS
        VBIND_ADD_CONSTRUCTORS(((vec3), (bool), (bool, vec3)), (("pos"), ("usequat"), ("usequat", "pos")))
        VBIND_ADD_MEMBERS(
            position,
            quaternion,
            lookDirection,
            usequat,
            useinit,
            usePhysicInterpolation,
            initPosition,
            initQuat,
            initLookDirection,
        )
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    VBIND_CLASS_DECLARE_ALIAS(ActionState::Stance, integer)

    #define CURRENT_CLASS_BINDING ActionState
    {
        VBIND_CREATE_CLASS
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(
            isTryingToAttack,
            isTryingToBlock,
            hasBlockedAttack,
            stun,
            blocking,
            attacking,
            isTryingToAttackTime,
            isTryingToBlockTime,
            hasBlockedAttackTime,
            stunTime,
            blockingTime,
            attackingTime,
            _stance,
            _wantedStance
        )
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING



    #define CURRENT_CLASS_BINDING statBar
    {
        VBIND_CREATE_CLASS
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(
            min, max, cur
        )
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    #define __DAMAGE_TYPE_BIND(t) (DamageTypeReverseMap[DamageType::t], DamageType::t)
    VBIND_ADD_ENUM(
        "DamageType", 
        __DAMAGE_TYPE_BIND(Pure),
        __DAMAGE_TYPE_BIND(Vital),
        __DAMAGE_TYPE_BIND(Heal),
        __DAMAGE_TYPE_BIND(VitalHeal),
        __DAMAGE_TYPE_BIND(Blunt),
        __DAMAGE_TYPE_BIND(Slash),
        __DAMAGE_TYPE_BIND(Piercing),
        __DAMAGE_TYPE_BIND(Frost),
        __DAMAGE_TYPE_BIND(Burn),
        __DAMAGE_TYPE_BIND(Thunder)
    )

    VBIND_CLASS_DECLARE_ALIAS(decltype(EntityStats::resistances), number[])

    #define CURRENT_CLASS_BINDING EntityStats
    {
        VBIND_CREATE_CLASS
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(
            alive,
            health, 
            stamina,
            adrenaline,
            resistances
        )
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    #define CURRENT_CLASS_BINDING AgentState
    {
        VBIND_CREATE_CLASS
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(
            state,
            stateName,
            lastUpdateTime,
            nextUpdateDelay,
            lastStateChangeTime,
        )
        VBIND_ADD_METHOD(Transition, ("newState", "Name"))
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    #define CURRENT_CLASS_BINDING MovementState
    {
        VBIND_CREATE_CLASS
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(
            wantedMoveDirection,
            wantedSpeed,
            speed,
            deplacementDirection,
            walkSpeed,
            sprintSpeed
        )
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING


    #define CURRENT_CLASS_BINDING Target
    {
        VBIND_CREATE_CLASS
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_METHODS(
            hasTarget,
            getTarget,
            setTarget
        )
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    VBIND_CLASS_DECLARE(Faction::Type)
    VBIND_ADD_ENUM(
        "FactionType",
        ("NEUTRAL", Faction::Type::NEUTRAL+1),
        ("ENVIRONEMENT", Faction::Type::ENVIRONEMENT+1),
        ("PLAYER", Faction::Type::PLAYER+1),
        ("PLAYER_ENEMY", Faction::Type::PLAYER_ENEMY+1),
        ("PLAYER_ENEMY2", Faction::Type::PLAYER_ENEMY2+1),
        ("TEST1", Faction::Type::TEST1+1),
        ("TEST2", Faction::Type::TEST2+1),
        ("MONSTERS", Faction::Type::MONSTERS+1),
        ("BANDITS", Faction::Type::BANDITS+1),
        ("PROVIDENCE", Faction::Type::PROVIDENCE+1),
        ("GUARDS", Faction::Type::GUARDS+1),
        ("CIVILIAN", Faction::Type::CIVILIAN+1),
        ("MEHIRLITS", Faction::Type::MEHIRLITS+1),
    )

    #define CURRENT_CLASS_BINDING Faction
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(type)
        VBIND_ADD_METHODS(
            areEnemy,
            areAlly
        )
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    VBIND_CLASS_DECLARE(CollideCategory)
    VBIND_ADD_ENUM(
        "CollideCategory",
        ("HITZONE", CollideCategory::HITZONE+1),
        ("ENVIRONEMENT", CollideCategory::ENVIRONEMENT+1)
    )

    #define CURRENT_CLASS_BINDING StainStatus
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(bloodyness, dirtyness, fatigue)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    #define CURRENT_CLASS_BINDING ItemInfos
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(price, damageMultiplier, staminaUseMultiplier, dmgType)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    #define CURRENT_CLASS_BINDING AgentProfile
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_METHODS(setRule, getRule, combine, toString)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    VBIND_CLASS_DECLARE_ALIAS(Items::Equipement, Items_Equipement)
    VBIND_CLASS_DECLARE_ALIAS(decltype(Items::equipped), Items_Equipement[])

    #define CURRENT_CLASS_BINDING Items::Equipement
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(id, item)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    VBIND_CLASS_DECLARE(EquipementSlots)
    VBIND_ADD_ENUM(
        "EquipementSlots",
        ("WEAPON_SLOT", EquipementSlots::WEAPON_SLOT+1),
        ("SECOND_HAND_SLOT", EquipementSlots::SECOND_HAND_SLOT+1),
        ("FOOT_SLOT", EquipementSlots::FOOT_SLOT+1)
    )

    #define CURRENT_CLASS_BINDING Items
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_MEMBERS(equipped)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    VBIND_CLASS_DECLARE(EntityModel)
    #define CURRENT_CLASS_BINDING EntityModel
    {
        VBIND_CREATE_CLASS        
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_METHODS(get)
        VBIND_ADD_MEMBERS(inScene)
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    #define CURRENT_CLASS_BINDING Entity
    {
        VBIND_CREATE_CLASS
        VBIND_ADD_CONSTRUCTORS((), ())
        VBIND_ADD_METHODS(toStr, is)
        VBIND_ADD_MEMBERS(ids)
        VBIND_ADD_ENTITY_COMPONENTS(
                EntityInfos,
                EntityGroupInfo,
                WidgetBackground,
                WidgetBox,
                WidgetButton,
                WidgetSprite,
                WidgetState,
                WidgetStyle,
                WidgetText,
                state3D,
                MovementState,
                ActionState,
                EntityStats,
                AgentState,
                Target,
                Faction,
                StainStatus,
                ItemInfos,
                AgentProfile,
                Items,
                State3D,
                DynamicState3D,
                HierarchyState3D,
                Movement,
                ComplexMovements,
                SkeletonAnimationState,
                EntityModel
        )
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING
}

bool operator==(const Component<state3D>::ComponentElem &a, const Component<state3D>::ComponentElem &b)
{
    return a.entity == b.entity;
}

Entity& lua__getAppRoot()
{
    EntityRef root = SubApps::getCurrentRoot(); 
    if(root)
        return *root.get();
    else
        throw std::runtime_error("No active app or app root");
}

// TODO: replace the runtime errors with returning nil when appropriate
void SanctiaLuaBindings::Utils(sol::state &lua)
{
    VBIND_INIT_HEADER_CATEGORY("GAME SPECIFIC UTILS")

    VBIND_ADD_FUNCTION_ALIAS(getAppRoot, lua__getAppRoot, ());

    VBIND_ADD_FUNCTIONS(
        (spawnEntity, ("name")),
        (getClosestVisibleAlly, ()),
        (getClosestVisibleEnemy, ())
    );

    VBIND_CLASS_DECLARE_ALIAS(JoltVulpine::Layers::Categories, PhysicLayer)
    VBIND_ADD_ENUM(
        "PhysicLayer",
        ("ENVIRONEMENT", JoltVulpine::Layers::Categories::ENVIRONEMENT),
        ("HIT_ZONE", JoltVulpine::Layers::Categories::HIT_ZONE),
        ("PICK_UP", JoltVulpine::Layers::Categories::PICK_UP),
        ("EDITOR1", JoltVulpine::Layers::Categories::EDITOR1),
        ("EDITOR2", JoltVulpine::Layers::Categories::EDITOR2)
    )

    VBIND_CLASS_DECLARE_ALIAS(JoltVulpine::RaycastResult, RaycastResult)
    #define CURRENT_CLASS_BINDING JoltVulpine::RaycastResult
    {
        VBIND_CREATE_CLASS
        VBIND_ADD_CONSTRUCTORS((), ())

        VBIND_ADD_MEMBERS(
            hit, entity, point
        )
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    VBIND_ADD_FUNCTION_ALIAS(simpleRayCast, JoltVulpine::simplRayCast, ("origin", "direction", "category"));
}

// TODO: make macro to automate this if necessary (might not be cause like how many globals do we even need?)
struct GG_Wrapper {
    static float getTimeOfDay() { return GG::timeOfDay; }
    static void setTimeOfDay(float v) { GG::timeOfDay = mod(v, 24.0f); }

    static bool getTimeOfDayCycleEnable() { return GG::timeOfDayCycleEnable; }
    static void setTimeOfDayCycleEnable(bool v) { GG::timeOfDayCycleEnable = v; }

    static Entity& getPlayerEntity() { 
        if(GG::playerEntity)
            return *GG::playerEntity; 
        else
            throw std::runtime_error("No player entity set");
    }
    static void setPlayerEntity(Entity& e) { 
        GG::playerEntity = std::make_shared<Entity>(e);
    }

    static BenchTimer& getEntityTime() { return GG::EntityTime; }
    static void setEntityTime(BenchTimer v) { GG::EntityTime = v; }

    static int getCurrentLanguage() { return GG::currentLanguage; }
    static void setCurrentLanguage(int v) { GG::currentLanguage = v; }

    void setEditorGridPositionScale(const vec4 &ps){EDITOR::gridPositionScale = ps;}
    void setEditorGridNormale(const vec3 &n){EDITOR::gridNormale = n;}
    void setEditorGridColor(const vec3 &c){EDITOR::gridColor = c;}
    vec3 getEditorGridColor(){return EDITOR::gridColor;}

    Draw &Draw(){return *GG::draw.get();};
};

void SanctiaLuaBindings::Globals(sol::state &lua)
{
    // GG::EntityTime.start();
    // lua.new_usertype<GG_Wrapper>(
    //     "GameGlobalsType", 
    //     "timeOfDay", sol::property(&GG_Wrapper::getTimeOfDay, &GG_Wrapper::setTimeOfDay),
    //     "timeOfDayCycleEnable", sol::property(&GG_Wrapper::getTimeOfDayCycleEnable, &GG_Wrapper::setTimeOfDayCycleEnable),
    //     "getPlayerEntity", &GG_Wrapper::getPlayerEntity,
    //     "setPlayerEntity", &GG_Wrapper::setPlayerEntity,
    //     "setEntityTime", &GG_Wrapper::setEntityTime,
    //     "getEntityTime", &GG_Wrapper::getEntityTime,
    //     "currentLanguage", sol::property(&GG_Wrapper::getCurrentLanguage, &GG_Wrapper::setCurrentLanguage)
    // );
    // lua["GameGlobals"] = GG_Wrapper();

    VBIND_CLASS_DECLARE(Draw)
    #define CURRENT_CLASS_BINDING Draw
    {
        VBIND_CREATE_CLASS
        VBIND_ADD_CONSTRUCTORS((), ())

        VBIND_ADD_METHODS(
            drawLine, drawSphere, drawBoxFromHalfExtents
        )
    }
    VBIND_CLASS_END
    #undef CURRENT_CLASS_BINDING

    #undef CURRENT_CLASS_BINDING

    VBIND_INIT_HEADER_CATEGORY("GAME GLOBALS")

    #define CURRENT_CLASS_BINDING GG_Wrapper
    VBIND_CLASS_DECLARE_ALIAS(CURRENT_CLASS_BINDING, GameGlobals)
    {
        VBIND_CREATE_CLASS
        VBIND_ADD_METHODS(
            getTimeOfDay,
            setTimeOfDay,
            setTimeOfDayCycleEnable,
            getTimeOfDayCycleEnable,
            getPlayerEntity,
            getCurrentLanguage,
            setCurrentLanguage,
            setEditorGridPositionScale,
            setEditorGridNormale,
            setEditorGridColor,
            getEditorGridColor,
            Draw
        )
    }
    luaHeader << "GameGlobals = {}\n";
    lua["GameGlobals"] = GG_Wrapper();
    #undef CURRENT_CLASS_BINDING
}