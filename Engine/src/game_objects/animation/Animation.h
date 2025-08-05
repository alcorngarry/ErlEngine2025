#ifndef ANIMATION_H
#define ANIMATION_H
#include<map>
#include"Bone.h"
#include"BoneInfo.h"

class Model;

class Animation
{
	public:
		Animation() = default;
		Animation(Model* model);
		void add_frame(std::vector<glm::vec3> translation, std::vector<glm::quat> rotation, std::vector<glm::vec3> scale);
		~Animation();
		std::vector<Bone*> m_bones;
		Model* m_model;
	private:
		
};

#endif // !ANIMATION_H
