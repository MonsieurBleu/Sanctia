#include <SanctiaEntity.hpp>

#include <glm/gtx/string_cast.hpp>
#include <glm/gtc/quaternion.hpp>

#include <deque>
#include <string>
#include <type_traits>

#include <User/StructureBinding.hpp>

#include <Flags.hpp>

using namespace glm;

template<typename Vec>
static float vecComponent(Vec *v, int i)
{
    if constexpr (std::is_arithmetic_v<Vec>)
        return float(*v);
    else
        return (*v)[i];
}

template<typename Vec, int Size, int MinLength = 2>
static void bindSwizzles(const char *components)
{
    static std::deque<std::string> names;
    // static const char components[] = "xyzw";

    for(int length = MinLength; length <= 4; length++)
    {
        int count = 1;
        for(int i = 0; i < length; i++) count *= Size;

        for(int combination = 0; combination < count; combination++)
        {
            int idx[4] = {0, 0, 0, 0};
            std::string name;
            for(int i = length-1, c = combination; i >= 0; i--, c /= Size)
                idx[i] = c % Size;
            for(int i = 0; i < length; i++)
                name += components[idx[i]];

            names.push_back(name);
            const char *key = names.back().c_str();
            const int a = idx[0], b = idx[1], c = idx[2], d = idx[3];

            switch (length)
            {
                case 1 : VulpineBind<FlagOperator>::Binder<Vec>().template virtualMember<Vec>(key, [](Vec *v){return *v;}); break;
                case 2 : VulpineBind<FlagOperator>::Binder<Vec>().template virtualMember<vec2>(key, [a, b](Vec *v){return vec2(vecComponent(v, a), vecComponent(v, b));}); break;
                case 3 : VulpineBind<FlagOperator>::Binder<Vec>().template virtualMember<vec3>(key, [a, b, c](Vec *v){return vec3(vecComponent(v, a), vecComponent(v, b), vecComponent(v, c));}); break;
                case 4 : VulpineBind<FlagOperator>::Binder<Vec>().template virtualMember<vec4>(key, [a, b, c, d](Vec *v){return vec4(vecComponent(v, a), vecComponent(v, b), vecComponent(v, c), vecComponent(v, d));}); break;
            }
        }
    }
}

void FlagOperator::BindAll()
{
    VulpineBind<FlagOperator>
        ::Binder<bool>(FlagOperator(FlagData::BOOL))
    ;

    VulpineBind<FlagOperator>
        ::Binder<std::string>(FlagOperator(FlagData::STRING))
    ;

    VulpineBind<FlagOperator>
        ::Binder<float>(FlagOperator(FlagData::FLOAT))
            .virtualMember<float>("abs", [](float *f){return abs(*f);})
    ;
    bindSwizzles<float, 1, 1>("xyzw");
    bindSwizzles<float, 1, 1>("rgba");

    VulpineBind<FlagOperator>
        ::Binder<int>(FlagOperator(FlagData::INT))
            .virtualMember<int>("abs", [](int *i){return abs(*i);})
    ;
    bindSwizzles<int, 1, 1>("xyzw");
    bindSwizzles<int, 1, 1>("rgba");
    
    VulpineBind<FlagOperator>
        ::Binder<vec2>(FlagOperator(FlagData::VEC2))
            .member<&vec2::x>()
            .member<&vec2::y>()
            .member<&vec2::r>()
            .member<&vec2::g>()
            .virtualMember<vec2>("normalize",[](vec2 *v){float l = length(*v); return l == 0.f ? vec2(0) : *v/l;})
            .virtualMember<float>("length", [](vec2 *v){return length(*v);})
            .virtualMember<float>("min", [](vec2 *v){return min(v->x, v->y);})
            .virtualMember<float>("max", [](vec2 *v){return max(v->x, v->y);})
    ;
    bindSwizzles<vec2, 2>("xyzw");
    bindSwizzles<vec2, 2>("rgba");

    VulpineBind<FlagOperator>
        ::Binder<vec3>(FlagOperator(FlagData::VEC3))
            .member<&vec3::x>()
            .member<&vec3::y>()
            .member<&vec3::z>()
            .member<&vec3::r>()
            .member<&vec3::g>()
            .member<&vec3::b>()
            .virtualMember<vec3>("normalize",[](vec3 *v){float l = length(*v); return l == 0.f ? vec3(0) : *v/l;})
            .virtualMember<float>("length", [](vec3 *v){return length(*v);})
            .virtualMember<float>("min", [](vec3 *v){return min(v->x, min(v->y, v->z));})
            .virtualMember<float>("max", [](vec3 *v){return max(v->x, max(v->y, v->z));})
            .virtualMember<quat>("quat", [](vec3 *v){return quat(*v);})
    ;
    bindSwizzles<vec3, 3>("xyzw");
    bindSwizzles<vec3, 3>("rgba");

    VulpineBind<FlagOperator>
        ::Binder<vec4>(FlagOperator(FlagData::VEC4))
            .member<&vec4::x>()
            .member<&vec4::y>()
            .member<&vec4::z>()
            .member<&vec4::w>()
            .member<&vec4::r>()
            .member<&vec4::g>()
            .member<&vec4::b>()
            .member<&vec4::a>()
            .virtualMember<vec4>("normalize",[](vec4 *v){float l = length(*v); return l == 0.f ? vec4(0) : *v/l;})
            .virtualMember<float>("length", [](vec4 *v){return length(*v);})
            .virtualMember<float>("min", [](vec4 *v){return min(min(v->x, v->y), min(v->z, v->w));})
            .virtualMember<float>("max", [](vec4 *v){return max(max(v->x, v->y), max(v->z, v->w));})
    ;
    bindSwizzles<vec4, 4>("xyzw");
    bindSwizzles<vec4, 4>("rgba");

    VulpineBind<FlagOperator>
        ::Binder<quat>(FlagOperator(FlagData::QUAT))
            .member<&quat::x>()
            .member<&quat::y>()
            .member<&quat::z>()
            .member<&quat::w>()
            .virtualMember<quat>("normalize",[](quat *q){return normalize(*q);})
            .virtualMember<vec3>("xyz", [](quat *q){return vec3(q->x, q->y, q->z);})
            .virtualMember<vec4>("xyzw", [](quat *q){return vec4(q->x, q->y, q->z, q->w);})
            .virtualMember<float>("length", [](quat *q){return length(*q);})
            .virtualMember<vec3>("euler", [](quat *q){return eulerAngles(*q);})
            .virtualMember<float>("pitch", [](quat *q){return pitch(*q);})
            .virtualMember<float>("yaw", [](quat *q){return yaw(*q);})
            .virtualMember<float>("roll", [](quat *q){return roll(*q);})
            .virtualMember<vec3>("axis", [](quat *q){return axis(*q);})
            .virtualMember<float>("angle", [](quat *q){return angle(*q);})
            .virtualMember<quat>("normalize", [](quat *q){return normalize(*q);})
            .virtualMember<quat>("conjugate", [](quat *q){return conjugate(*q);})
            .virtualMember<quat>("inverse", [](quat *q){return inverse(*q);})
    ;

    VulpineBind<FlagOperator>
        ::Binder<EntityInfos>()
            .member<&EntityInfos::name>()
    ;

    VulpineBind<FlagOperator>
        ::Binder<EntityGroupInfo>()
            .member<&EntityGroupInfo::parent>()
    ;

    VulpineBind<FlagOperator>
        ::Binder<State3D>()
            .member<&State3D::isActive>()
            .member<&State3D::position>()
            .member<&State3D::rotation>()
            .member<&State3D::scale>()
    ;

    VulpineBind<FlagOperator>
        ::Binder<HierarchyState3D>()
            .member<&HierarchyState3D::isActive>()
            .member<&HierarchyState3D::position>()
            .member<&HierarchyState3D::rotation>()
            .member<&HierarchyState3D::scale>()
            .virtualMember<int>("type", [](HierarchyState3D * e){return (int)e->type;})
    ;

    VulpineBind<FlagOperator>
        ::Binder<SoftGoal<vec3>>()
            .member<&SoftGoal<vec3>::goal>()
            .member<&SoftGoal<vec3>::current>()
    ;

    VulpineBind<FlagOperator>
        ::Binder<SoftGoal<float>>()
            .member<&SoftGoal<float>::goal>()
            .member<&SoftGoal<float>::current>()
    ;

    VulpineBind<FlagOperator>
        ::Binder<TimedValue<bool>>()
            .member<bool>("get", [](TimedValue<bool> *g){return (bool *)&g->get();})
            .virtualMember<float>("timeSinceChange", [](TimedValue<bool>*g){return g->timeSinceChange();})
            .virtualMember<float>("previousTimeSinceChange", [](TimedValue<bool> *g){return g->previousTimeSinceChange();})
    ;

    VulpineBind<FlagOperator>
        ::Binder<HardGoal<bool>>()
            .member<bool>("goal", [](HardGoal<bool> *g){return (bool *)&g->getGoal();})
            .member<bool>("current", [](HardGoal<bool> *g){return (bool *)&g->getCurrent();})
            .virtualMember<bool>("isGoalMet", [](HardGoal<bool> *g){return g->isGoalMet();})
            .virtualMember<float>("timeSinceGoalChange", [](HardGoal<bool> *g){return g->timeSinceGoalChange();})
            .virtualMember<float>("timeSinceGoalMet", [](HardGoal<bool> *g){return g->timeSinceGoalMet();})
    ;

    VulpineBind<FlagOperator>
        ::Binder<Movement>()
            .member<&Movement::look>()
            .member<&Movement::direction>()
            .member<&Movement::speed>()
            .member<&Movement::groundCollision>()
            .member<&Movement::grounded>()
            .member<&Movement::sprint>()
            .member<&Movement::walkSpeed>()
            .member<&Movement::groundNormal>()
            .member<&Movement::lastGroundPosition>()
            .member<&Movement::jogSpeed>()
            .member<&Movement::sprintSpeed>()
            .member<&Movement::speedSteps>()
            .member<&Movement::currentSpeedStep>()
    ;

    VulpineBind<FlagOperator>
        ::Binder<ComplexMovements>()
            .member<&ComplexMovements::climbAnimSpeed>()
            .member<&ComplexMovements::closestSurface>()
            .member<&ComplexMovements::closestEdge>()
            .member<&ComplexMovements::closestEdgeNormal>()
            .member<&ComplexMovements::closestWall>()
            .member<&ComplexMovements::closestWallNormal>()
            .member<&ComplexMovements::animationInitialPosition>()
            .member<&ComplexMovements::animationInitialRotation>()
            .member<&ComplexMovements::lastWallJumpDirection>()
            .member<&ComplexMovements::climb>()
            .member<&ComplexMovements::jump>()
            .member<&ComplexMovements::wallJump>()
    ;

    VulpineBind<FlagOperator>
        ::Binder<Gauge>()
            .member<&Gauge::min>()
            .member<&Gauge::max>()
            .member<&Gauge::current>()
            .virtualMember<float>("fraction", [](Gauge *g){return g->getFraction();})
    ;

    VulpineBind<FlagOperator>
        ::Binder<Gauges>()
            .member<&Gauges::fatigue>()
            .member<&Gauges::stamina>()
    ;

    #define component(T) \
            member<T>(#T,  \
                [](EntityRef *e) \
                { return e and e->get() and e->get()->has<T>() ? &e->get()->comp<T>() : nullptr;} \
            ) \
            .virtualMember<bool>("has"#T,  \
                [](EntityRef *e){return e and e->get() and e->get()->has<T>();} \
            )

    #define componentCategory(c) \
            member<int>("id_"#c, [](EntityRef *e){return e and e->get() ? &e->get()->ids[ComponentCategory:: c] : nullptr;})

    VulpineBind<FlagOperator>
        ::Binder<EntityRef>(FlagOperator(FlagData::ENTITY))
            .member<std::string>("name", [](EntityRef *e){return e and e->get() ? &e->get()->comp<EntityInfos>().name : nullptr;})
            .componentCategory(ENTITY_LIST)
            .componentCategory(DATA_DYNAMIC)  
            .componentCategory(DATA_HIERARCHY)
            .componentCategory(UI)
            .componentCategory(GRAPHIC)            
            .componentCategory(GRAPHIC_DYNAMIC)    
            .componentCategory(PHYSIC)            
            .componentCategory(PHYSIC_DYNAMIC)   
            .componentCategory(SOUND)             
            .componentCategory(NAVIGATION)         
            .componentCategory(AI)                 
            .componentCategory(SCRIPTING)
            .component(EntityInfos)
            .component(EntityGroupInfo)
            .component(State3D)
            .component(HierarchyState3D)
            .component(Movement)
            .component(ComplexMovements)
            .component(Gauges)
            .component(Target)
    ;
}

EntityRef entityRef(Entity& ent)
{
    // TODO: if no shared_ptr, return null
    return ent.weak_from_this().lock();
}

const char* getEntityName(EntityRef ent)
{
    return ent->comp<EntityInfos>().name.c_str();
}