#ifndef BONE_H
#define BONE_H
#define GLM_ENABLE_EXPERIMENTAL
#include<glm/glm.hpp>
#include<glm/gtx/quaternion.hpp>
#include<assimp/scene.h>
#include<string>
#include<vector>
#include"BoneInfo.h"

struct KeyPosition
{
	glm::vec3 position;
	float timeStamp;
};

struct KeyRotation
{
	glm::quat orientation;
	float timeStamp;
};

struct KeyScale
{
	glm::vec3 scale;
	float timeStamp;
};

struct Frame {
	glm::vec3 translation;
	glm::quat rotation;
	glm::vec3 scale;
};

class Bone
{
public:
	Bone(const std::string& name, int id);
	void add_animation_frame(Frame* frame);
	void update(float animationTime);
	glm::mat4 get_local_transform() const;
	std::string get_bone_name() const;
	int get_bone_id() const;
	int get_position_index(float animationTime) const;
	int get_rotation_index(float animationTime) const;
	int get_scale_index(float animationTime) const;

private:
	std::vector<KeyPosition> m_Positions;
	std::vector<KeyRotation> m_Rotations;
	std::vector<KeyScale> m_Scales;

	std::vector<Frame*> frames;
	int m_NumPositions;
	int m_NumRotations;
	int m_NumScalings;

	glm::mat4 m_LocalTransform;
	std::string m_Name;
	int m_ID;

	float get_scale_factor(float lastTimeStamp, float nextTimeStamp, float animationTime) const;
	glm::mat4 interpolation_position(float animationTime);
	glm::mat4 interpolation_rotation(float animationTime);
	glm::mat4 interpolation_scaling(float animationTime);
};

#endif // !BONE_H
