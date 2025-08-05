#ifndef BONE_INFO_H
#define BONE_INFO_H
#include<glm/glm.hpp>

struct BoneInfo
{
	int id;
	int parentId;
	std::vector<BoneInfo*> children;
	std::string boneName;
	glm::mat4 offset;
};

//struct SQT
//{
//    Quaternion rotation;    // Q: quaternion
//    V3         translation; // T: translation
//    f32        scale;       // S: scale
//};
//
//inline SQT lerp(SQT a, f32 t, SQT b)
//{
//    // Should note that if we're using this to blend between animations, it might still give unwanted results. Check out Casey's video about quaternion double-cover and the rest pose neighborhood.
//    SQT r = {};
//    r.rotation = nlerp(a.rotation, t, b.rotation);
//    r.translation = lerp(a.translation, t, b.translation);
//    r.scale = lerp(a.scale, t, b.scale);
//    return r;
//}
//
//struct Pose_Joint_Info
//{
//    // Joint-space matrices (relative to parent) for all keyframes (i.e. array.count == num_samples)
//    Array<SQT> matrices;
//    String8    name;
//    s32        parent_id;
//};
//
//struct Sampled_Animation
//{
//    Array<Pose_Joint_Info> joints; // array.count == num_joints
//    String8 name;
//
//    f64 duration;    // In seconds.
//    s32 num_samples; // Number of frames exported from 3D software for this animation.
//    s32 frame_rate;  // Frames/samples per second
//};

#endif // !BONE_INFO_H
