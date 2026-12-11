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
static float component(Vec *v, int i)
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
                case 2 : VulpineBind<FlagOperator>::Binder<Vec>().template virtualMember<vec2>(key, [a, b](Vec *v){return vec2(component(v, a), component(v, b));}); break;
                case 3 : VulpineBind<FlagOperator>::Binder<Vec>().template virtualMember<vec3>(key, [a, b, c](Vec *v){return vec3(component(v, a), component(v, b), component(v, c));}); break;
                case 4 : VulpineBind<FlagOperator>::Binder<Vec>().template virtualMember<vec4>(key, [a, b, c, d](Vec *v){return vec4(component(v, a), component(v, b), component(v, c), component(v, d));}); break;
            }
        }
    }
}
void FlagOperator::BindAll()
{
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
}