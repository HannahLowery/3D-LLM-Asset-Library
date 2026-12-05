#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <cstdio>
#include <cfloat>
static void walk(const aiScene* s, aiNode* n, aiMatrix4x4 m, float* lo, float* hi) {
    m = m * n->mTransformation;
    for (unsigned i = 0; i < n->mNumMeshes; i++) { aiMesh* me = s->mMeshes[n->mMeshes[i]];
        for (unsigned v = 0; v < me->mNumVertices; v++) { aiVector3D p = m * me->mVertices[v];
            float c[3] = {p.x, p.y, p.z}; for (int k = 0; k < 3; k++) { if (c[k] < lo[k]) lo[k] = c[k]; if (c[k] > hi[k]) hi[k] = c[k]; } } }
    for (unsigned i = 0; i < n->mNumChildren; i++) walk(s, n->mChildren[i], m, lo, hi);
}
int main(int argc, char** argv) {
    for (int a = 1; a < argc; a++) {
        Assimp::Importer imp;
        const aiScene* s = imp.ReadFile(argv[a], aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_JoinIdenticalVertices | aiProcess_SortByPType);
        if (!s) { printf("%-22s FAILED %s\n", argv[a], imp.GetErrorString()); continue; }
        float lo[3] = {FLT_MAX, FLT_MAX, FLT_MAX}, hi[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
        walk(s, s->mRootNode, aiMatrix4x4(), lo, hi);
        bool uv = s->mNumMeshes && s->mMeshes[0]->HasTextureCoords(0);
        printf("%-22s x %7.3f..%7.3f  y %7.3f..%7.3f  z %7.3f..%7.3f  height(y)=%.3f uv=%d\n", argv[a], lo[0], hi[0], lo[1], hi[1], lo[2], hi[2], hi[1]-lo[1], uv);
    }
}
