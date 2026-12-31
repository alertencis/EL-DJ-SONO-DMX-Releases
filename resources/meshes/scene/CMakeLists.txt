project(scene_meshes)

# The objects of the scene library and their pictures
file(GLOB SCENE_FILES "${CMAKE_CURRENT_SOURCE_DIR}/*.dae" "${CMAKE_CURRENT_SOURCE_DIR}/*.png")
install(FILES ${SCENE_FILES} DESTINATION ${INSTALLROOT}/${MESHESDIR}/scene)
