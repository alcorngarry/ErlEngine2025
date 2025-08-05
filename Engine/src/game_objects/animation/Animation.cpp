#include"Animation.h"
#include"game_objects/Model.h"

Animation::Animation(Model* model)
{
	m_model = model;
}

void Animation::add_frame(std::vector<glm::vec3> translation, std::vector<glm::quat> rotation, std::vector<glm::vec3> scale)
{
	//m_frames.push_back(new Frame{ translation, rotation, scale });
}

Animation::~Animation()
{
}