#include"Renderer.h"

std::vector<GameObject*> m_skinned_entities;
std::map<uint16_t, GameObject*> m_entities, m_lights;
std::vector<ErlPhysics::Ray*> m_rays;

Shader* shaderProgram;
Shader* lightShaderProgram;
Shader* skinnedShaderProgram;
Shader* pickingShaderProgram;
Shader* cubemapShaderProgram;
Shader* grassShaderProgram;
Shader* lineShaderProgram;
Shader* aabbShaderProgram;

SkyBox* m_skybox;
Camera* m_render_camera;

glm::mat4 view, projection;
glm::vec3 delta(0.0f);
glm::vec3 out_origin;
glm::vec3 out_direction = glm::vec3(0.0f, 0.0f, 0.0f);

//move later
float tMin = 0.0f;
float tMax = 100000.0f;

int selectedIndex = -1;
int m_windowWidth, m_windowHeight;

void Renderer::init_render(GLFWwindow* window)
{
	shaderProgram = new Shader("C:/Dev/opengl_code/Erl/Erl/Engine/src/renderer/shaders/default.vert.glsl", "C:/Dev/opengl_code/Erl/Erl/Engine/src/renderer/shaders/default.frag.glsl");
	lightShaderProgram = new Shader("C:/Dev/opengl_code/Erl/Erl/Engine/src/renderer/shaders/light.vert.glsl", "C:/Dev/opengl_code/Erl/Erl/Engine/src/renderer/shaders/light.frag.glsl");
	skinnedShaderProgram = new Shader("C:/Dev/opengl_code/Erl/Erl/Engine/src/renderer/shaders/skinned.vert.glsl", "C:/Dev/opengl_code/Erl/Erl/Engine/src/renderer/shaders/skinned.frag.glsl");
	pickingShaderProgram = new Shader("C:/Dev/opengl_code/Erl/Erl/Engine/src/renderer/shaders/picking.vert.glsl", "C:/Dev/opengl_code/Erl/Erl/Engine/src/renderer/shaders/picking.frag.glsl");
	cubemapShaderProgram = new Shader("C:/Dev/opengl_code/Erl/Erl/Engine/src/renderer/shaders/cubemap.vert.glsl", "C:/Dev/opengl_code/Erl/Erl/Engine/src/renderer/shaders/cubemap.frag.glsl");
	lineShaderProgram = new Shader("C:/Dev/opengl_code/Erl/Erl/Engine/src/renderer/shaders/line.vert.glsl", "C:/Dev/opengl_code/Erl/Erl/Engine/src/renderer/shaders/line.frag.glsl");
	aabbShaderProgram = new Shader("C:/Dev/opengl_code/Erl/Erl/Engine/src/renderer/shaders/aabb.vert.glsl", "C:/Dev/opengl_code/Erl/Erl/Engine/src/renderer/shaders/aabb.frag.glsl");
	grassShaderProgram = new Shader("C:/Dev/opengl_code/Erl/Erl/Engine/src/renderer/shaders/grass.vert.glsl", "C:/Dev/opengl_code/Erl/Erl/Engine/src/renderer/shaders/grass.frag.glsl", "C:/Dev/opengl_code/Erl/Erl/Engine/src/renderer/shaders/grass.gs.glsl");
	glfwGetWindowSize(window, &m_windowWidth, &m_windowHeight);
}

void Renderer::add_sky_box(SkyBox* skybox)
{
	m_skybox = skybox;
}

void Renderer::add_render_object(GameObject* gameObject)
{
	m_entities[gameObject->instanceId] = gameObject;
}

void Renderer::remove_render_object(uint16_t uniqueID)
{
	m_entities.erase(uniqueID);
	selectedIndex = -1;
}

void Renderer::add_light_render_object(GameObject* gameObject)
{
	m_lights[gameObject->instanceId] = gameObject;
}

void Renderer::add_skinned_render_object(GameObject* skinnedGameObject)
{
	m_skinned_entities.push_back(skinnedGameObject);
}

void Renderer::render(Camera* camera)
{
	view = camera->get_view_matrix();
	projection = camera->get_projection_matrix();
	m_render_camera = camera;

	//draw first for environment mapping
	cubemapShaderProgram->use();
	cubemapShaderProgram->setInt("skybox", 1);
	cubemapShaderProgram->setMat4("view", glm::mat4(glm::mat3(view)));
	cubemapShaderProgram->setMat4("projection", projection);
	m_skybox->draw();

	skinnedShaderProgram->use();
	if (!m_lights.empty())
	{
		//fix this
		skinnedShaderProgram->setVec3("lightPos", m_lights[22]->Position);
	}
	else {
		std::cout << "NO LIGHTS FOUND" << std::endl;
		skinnedShaderProgram->setVec3("lightPos", glm::vec3(0.0f, 800.0f, 0.0f));
	}
	skinnedShaderProgram->setVec3("lightColor", glm::vec3(1.0f));
	skinnedShaderProgram->setInt("skybox", 1);

	for (GameObject* skinned_entity : m_skinned_entities)
	{
		Renderer::draw_skinned(skinned_entity->GameModel, skinned_entity->ModelMatrix, skinned_entity->boneTransforms);
	}

	shaderProgram->use();
	if (!m_lights.empty())
	{
		shaderProgram->setVec3("lightPos", m_lights[22]->Position);
	}
	else {
		std::cout << "NO LIGHTS FOUND" << std::endl;
		shaderProgram->setVec3("lightPos", glm::vec3(0.0f, 800.0f, 0.0f));
	}
	shaderProgram->setVec3("lightColor", glm::vec3(1.0f));

	for (const auto& m_entity : m_entities)
	{
		//shaderProgram->setBool("selected", m_entity.first == Renderer::get_selected_index());
		shaderProgram->setBool("selected", false);
		Renderer::draw_static(shaderProgram, m_entity.second->GameModel, m_entity.second->ModelMatrix);
	}

	//render_grass(glm::vec3(0.0f), camera);
	draw_rays();
	draw_bones();

	lightShaderProgram->use();
	for (const auto& light : m_lights)
	{
		lightShaderProgram->setVec3("lightColor", glm::vec3(.1f));
		Renderer::draw_static(lightShaderProgram, light.second->GameModel, light.second->ModelMatrix);
	}

	aabbShaderProgram->use();
	aabbShaderProgram->setMat4("view", view);
	aabbShaderProgram->setMat4("projection", projection);
	std::set<uint16_t> ids = ErlPhysics::get_collided_objects();
	for (const auto& m_entity : m_entities)
	{
		if (ids.find(m_entity.first) != ids.end())
		{
			aabbShaderProgram->setVec3("color", glm::vec3(0.0f, 1.0f, 0.0f));
		}
		else {
			aabbShaderProgram->setVec3("color", glm::vec3(0.0f, 0.0f, 1.0f));
		}
		draw_aabb(m_entity.second->GameModel->getMinAABB(), m_entity.second->GameModel->getMaxAABB(), m_entity.second->AABBMatrix);
	}

	for (const auto& m_entity : m_skinned_entities)
	{
		if (ids.find(m_entity->instanceId) != ids.end())
		{
			aabbShaderProgram->setVec3("color", glm::vec3(0.0f, 1.0f, 0.0f));
		}
		else {
			aabbShaderProgram->setVec3("color", glm::vec3(0.0f, 0.0f, 1.0f));
		}
		draw_aabb(m_entity->GameModel->getMinAABB(), m_entity->GameModel->getMaxAABB(), m_entity->AABBMatrix);
	}
}

void Renderer::render_grass(glm::vec3 pos)
{
	grassShaderProgram->use();
	grassShaderProgram->setMat4("VP", m_render_camera->get_projection_matrix() * m_render_camera->get_view_matrix());
	grassShaderProgram->setVec3("cameraPos", m_render_camera->get_camera_pos());

	glm::vec3 points[10000];
	int k = 0;

	for (int i = 0; i < 100; i++)
	{
		for (int j = 0; j < 100; j++)
		{
			points[k] = glm::vec3(i * 5, 0.0f, j * 5);
			k++;
		}
	}

	unsigned int VAO, VBO;

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, AssetManager::get_grass());

	glGenVertexArrays(1, &VAO);
	glBindVertexArray(VAO);

	glGenBuffers(1, &VBO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(points), &points[0], GL_STATIC_DRAW);
	
	glEnableVertexAttribArray(0);

	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);  

	glDrawArrays(GL_POINTS, 0, 10000);

	glDisableVertexAttribArray(0);
}

void Renderer::draw_skinned(Model* model, glm::mat4 modelMatrix, std::vector<glm::mat4>* transform)
{
	skinnedShaderProgram->setMat4("view", view);
	skinnedShaderProgram->setMat4("projection", projection);
	//skinnedShaderProgram->setMat4("model", modelMatrix);
	model->draw(*skinnedShaderProgram, modelMatrix);
}

void Renderer::draw_static(Shader* shader, Model* model, glm::mat4 modelMatrix)
{
	shader->setVec3("viewPos", m_render_camera->get_camera_pos());
	shader->setMat4("view", view);
	shader->setMat4("projection", projection);
	shader->setMat4("model", modelMatrix);
	model->draw(*shaderProgram);
}

// these are all inefficient creating and deleting buffers but who cares for now.
void Renderer::draw_aabb(const glm::vec3& minAABB, const glm::vec3& maxAABB, const glm::mat4& model)
{
	aabbShaderProgram->setMat4("model", model);

	const GLfloat vertices[] = {
		minAABB.x, minAABB.y, minAABB.z,
		minAABB.x, minAABB.y, maxAABB.z,
		minAABB.x, maxAABB.y, minAABB.z,
		minAABB.x, maxAABB.y, maxAABB.z,
		maxAABB.x, minAABB.y, minAABB.z,
		maxAABB.x, minAABB.y, maxAABB.z,
		maxAABB.x, maxAABB.y, minAABB.z,
		maxAABB.x, maxAABB.y,maxAABB.z
	};

	const GLuint indices[] = {
		0, 1, 1, 3, 3, 2, 2, 0,
		4, 5, 5, 7, 7, 6, 6, 4,
		0, 4, 1, 5, 2, 6, 3, 7
	};

	unsigned int VAO, VBO, EBO;
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glGenBuffers(1, &EBO);

	glBindVertexArray(VAO);

	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), (GLvoid*)0);
	glEnableVertexAttribArray(0);

	glBindVertexArray(0);
	glBindVertexArray(VAO);
	glDrawElements(GL_LINES, 24, GL_UNSIGNED_INT, 0);
	glBindVertexArray(0);

	glDeleteVertexArrays(1, &VAO);
	glDeleteBuffers(1, &VBO);
	glDeleteBuffers(1, &EBO);
}

void Renderer::draw_bones()
{
	lineShaderProgram->use();
	lineShaderProgram->setMat4("view", view);
	lineShaderProgram->setMat4("projection", projection);
	
	glDisable(GL_DEPTH_TEST);

	std::vector<glm::vec3> colors;
	colors.push_back(glm::vec3(1.0f, 0.0f, 0.0f));
	colors.push_back(glm::vec3(1.0f, 1.0f, 0.0f));
	colors.push_back(glm::vec3(1.0f, 1.0f, 0.0f));
	colors.push_back(glm::vec3(0.0f, 1.0f, 1.0f));
	colors.push_back(glm::vec3(0.0f, 0.0f, 1.0f));
	colors.push_back(glm::vec3(1.0f, 0.0f, 1.0f));
	int i = 0;

	for (const auto& m_entity : m_skinned_entities)
	{
		std::vector<glm::vec3> lines;
		lineShaderProgram->setVec3("color", colors.at(i));

		//for (int i = 0; i < m_entity->GameModel->m_animator->m_FinalBoneMatrices.size(); ++i) {
		//	glm::mat4 worldMat = m_entity->GameModel->m_animator->m_BoneInfoMap[std::to_string(i)].offset;
		//	glm::vec3 wierd = worldMat[3];
		//	glm::vec3 position = glm::vec3(m_entity->ModelMatrix * worldMat[3]);
		//	lines.push_back(position);
		//	lines.push_back(position + glm::vec3(0.0f, 10.0f, 10.0f));
		//}

		GLuint vao, vbo;
		glGenVertexArrays(1, &vao);
		glGenBuffers(1, &vbo);
		glBindVertexArray(vao);
		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBufferData(GL_ARRAY_BUFFER, lines.size() * sizeof(glm::vec3), lines.data(), GL_DYNAMIC_DRAW);

		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);

		glBindVertexArray(vao);
		glDrawArrays(GL_LINES, 0, lines.size());

		glDeleteBuffers(1, &vbo);
		glDeleteVertexArrays(1, &vao);
		i++;
	}

	glEnable(GL_DEPTH_TEST);
}

void Renderer::draw_rays()
{
	lineShaderProgram->use();
	lineShaderProgram->setMat4("view", view);
	lineShaderProgram->setMat4("projection", projection);
	lineShaderProgram->setVec3("color", glm::vec3(0.0f, 1.0f, 0.0f));

	for (ErlPhysics::Ray* ray : ErlPhysics::get_rays())
	{
		glm::vec3 startPoint = ray->origin;
		glm::vec3 endPoint = ray->origin + (ray->direction * ray->length);

		float vertices[] = {
			ray->origin.x, ray->origin.y, ray->origin.z,
			endPoint.x, endPoint.y, endPoint.z,
		};

		unsigned int VAO, VBO;
		glGenVertexArrays(1, &VAO);
		glGenBuffers(1, &VBO);

		glBindVertexArray(VAO);
		glBindBuffer(GL_ARRAY_BUFFER, VBO);

		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

		glEnableVertexAttribArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0);

		glBindVertexArray(VAO);
		glDrawArrays(GL_LINES, 0, 2);
		glDeleteVertexArrays(1, &VAO);
		glDeleteBuffers(1, &VBO);
	}
}

void Renderer::select_entity(float xpos, float ypos)
{
	glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	pickingShaderProgram->use();

	pickingShaderProgram->setMat4("view", view);
	pickingShaderProgram->setMat4("projection", projection);

	for (const auto& pair : m_entities)
	{
		int r = (pair.first & 0x000000FF) >> 0;
		int g = (pair.first & 0x0000FF00) >> 8;
		int b = (pair.first & 0x00FF0000) >> 16;

		pickingShaderProgram->setVec4("PickingColor", glm::vec4((float)r / 255.0, (float)g / 255.0, (float)b / 255.0, 1.0f));
		Renderer::draw_static(pickingShaderProgram, pair.second->GameModel, pair.second->ModelMatrix);
		glGetError();
	}

	for (const auto& pair : m_lights)
	{
		int r = (pair.first & 0x000000FF) >> 0;
		int g = (pair.first & 0x0000FF00) >> 8;
		int b = (pair.first & 0x00FF0000) >> 16;

		pickingShaderProgram->setVec4("PickingColor", glm::vec4((float)r / 255.0, (float)g / 255.0, (float)b / 255.0, 1.0f));
		Renderer::draw_static(pickingShaderProgram, pair.second->GameModel, pair.second->ModelMatrix);
		glGetError();
	}

	glDisableVertexAttribArray(0);
	glFlush();
	glFinish();

	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	unsigned char data[4];
	glReadPixels(xpos, m_windowHeight - ypos - 1, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, data);

	int pickedID = data[0] + (data[1] * 256) + (data[2] * 256 * 256);

	if (!(pickedID == 0x00ffffff))
	{
		std::ostringstream oss;
		oss << "selected mesh id: " << pickedID;
		std::cout << oss.str() << std::endl;
		
		if(pickedID < (int)m_entities.size()) selectedIndex = pickedID;
	}

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

int Renderer::get_selected_index()
{
	return selectedIndex;
}

void Renderer::set_selected_index(int i)
{
	selectedIndex = i;
}

void Renderer::deselect_index()
{
	selectedIndex = -1;
}

float Renderer::get_window_width()
{
	return m_windowWidth;
}

float Renderer::get_window_height()
{
	return m_windowHeight;
}