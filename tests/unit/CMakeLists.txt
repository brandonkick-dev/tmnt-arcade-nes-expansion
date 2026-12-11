# unit tests of the custom gameplay modules: no ROM, no assets, no SDL

file(GLOB TMNT_UNIT_TESTS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/test_*.c)
foreach(source IN LISTS TMNT_UNIT_TESTS)
	get_filename_component(name ${source} NAME_WE)
	add_executable(${name} ${source})
	target_include_directories(${name} PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/custom
    ${CMAKE_SOURCE_DIR}/custom/entities
    ${CMAKE_SOURCE_DIR}/custom/stages
    ${CMAKE_SOURCE_DIR}/custom/bosses
)
	if(TARGET tmnt_custom)
		target_link_libraries(${name} PRIVATE tmnt_custom)
	endif()
	add_test(NAME ${name} COMMAND ${name})
endforeach()

add_test(NAME guardrails
	COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/guardrails.cmake)
