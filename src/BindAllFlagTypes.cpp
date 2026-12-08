#include <glm/glm.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/string_cast.hpp>

#include <User/StructureBinding.hpp>

using namespace glm;

void FlagOperator::BindAll()
{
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
}