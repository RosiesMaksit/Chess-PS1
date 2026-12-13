#include <scene.hpp>
#include <types.hpp>

int Scene::Initialize() {
    camera.Pos2D.vector = {0, 0, 0};
    camera.Pos3D.vector = {0, 0, 0};
    camera.Rot3D.vector = {0, 0, 0};
    return 0;
}

void Scene::Update() {
    
}

void Scene::Shutdown() {
}
