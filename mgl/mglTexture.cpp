////////////////////////////////////////////////////////////////////////////////
//
// Textures
//
// Copyright (c) 2022-26 by Carlos Martinho
//
////////////////////////////////////////////////////////////////////////////////

#include "./mglTexture.hpp"
#include "../libraries/stb/stb_image.h"

#include <cassert>
#include <iostream>
#include <stdexcept>

namespace mgl {

//////////////////////////////////////////////////////////////////// TextureInfo

TextureInfo::TextureInfo(GLuint _index, const std::string &_uniform,
                         Texture *_texture, Sampler *_sampler)
    : unit(GL_TEXTURE0 + _index), index(_index), uniform(_uniform),
      texture(_texture), sampler(_sampler) {
  assert(index < GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS);
}

void TextureInfo::updateShader(ShaderProgram *shader) {
  assert(shader != nullptr);
  assert(texture != nullptr);
  assert(sampler != nullptr);
  assert(shader->Uniforms.find(uniform) != shader->Uniforms.end());

  // Note that Direct State Access (DSA, OpenGL 4.5+) allows direct manipulation
  // of objects without first binding them to the context, but there are still
  // some exceptions (shaders, drawing commands, OpenGL context, texture unit
  // activation, etc.) so binding is still recommended.
  glActiveTexture(unit);
  texture->bind();
  sampler->bind(index);

  glUniform1i(shader->Uniforms.at(uniform).index, static_cast<GLint>(index));
}

//////////////////////////////////////////////////////////////////////// Texture

Texture::Texture() : id(0) {}

Texture::~Texture() { destroy(); }

void Texture::destroy() {
  if (id != 0) {
    glDeleteTextures(1, &id);
    id = 0;
  }
}

Texture::Texture(Texture &&other) noexcept : id(other.id) { other.id = 0; }

Texture &Texture::operator=(Texture &&other) noexcept {
  if (this != &other) {
    destroy();
    id = other.id;
    other.id = 0;
  }
  return *this;
}

///////////////////////////////////////////////////////////////// TextureCubeMap

void TextureCubeMap::bind() const { glBindTexture(GL_TEXTURE_CUBE_MAP, id); }

void TextureCubeMap::unbind() const { glBindTexture(GL_TEXTURE_CUBE_MAP, 0); }

struct CubemapData {
  const char *id;
  const GLenum target;
};
static const CubemapData CUBEMAP_TEXTURES[] = {
    {"right", GL_TEXTURE_CUBE_MAP_POSITIVE_X},
    {"left", GL_TEXTURE_CUBE_MAP_NEGATIVE_X},
    {"top", GL_TEXTURE_CUBE_MAP_POSITIVE_Y},
    {"bottom", GL_TEXTURE_CUBE_MAP_NEGATIVE_Y},
    {"front", GL_TEXTURE_CUBE_MAP_POSITIVE_Z},
    {"back", GL_TEXTURE_CUBE_MAP_NEGATIVE_Z}};

void TextureCubeMap::loadCubeMap(const std::string &prefix,
                                 const std::string &suffix) {
  destroy();
  stbi_set_flip_vertically_on_load(false);
  glGenTextures(1, &id);
  glBindTexture(GL_TEXTURE_CUBE_MAP, id);

  for (const auto &t : CUBEMAP_TEXTURES) {
    std::string filename = prefix + t.id + suffix;
    int width, height, channels;
    std::cout << "Loading cubemap file " << filename << "... ";
    unsigned char *image =
        stbi_load(filename.c_str(), &width, &height, &channels, STBI_rgb_alpha);
    if (image == nullptr) {
      glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
      destroy();
      std::cout << "error." << std::endl;
      throw std::runtime_error("Failed to load cube map image.");
    } else {
      std::cout << "ok. " << std::endl;
    }
    glTexImage2D(t.target, 0, GL_RGBA, width, height, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, image);
    stbi_image_free(image);
  }
  glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}

////////////////////////////////////////////////////////////////////////////////
} // namespace mgl
