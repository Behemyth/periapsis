add_executable(periapsis_honesty_tests)

set_target_properties(periapsis_honesty_tests
	PROPERTIES
	LINKER_LANGUAGE CXX
	CXX_STANDARD 23
	CXX_STANDARD_REQUIRED ON
	CXX_EXTENSIONS NO
)

target_link_libraries(periapsis_honesty_tests
	PRIVATE
	synodic::periapsis
	synodic::honesty_testing
	synodic::honesty_main
)

target_sources(periapsis_honesty_tests
	PRIVATE
	test_geometry.cpp
	test_matrix.cpp
	test_quaternion.cpp
	test_vector.cpp
	test_statistics.cpp
	test_statistics_remaining.cpp
	test_types.cpp
	test_utility.cpp
)

if(COMMAND cppython_apply_test_runtime)
	cppython_apply_test_runtime(periapsis_honesty_tests)
endif()

discover_tests(COMMAND periapsis_honesty_tests
	DISCOVERY_ARGS list
	DISCOVERY_MATCH "^utility\\.basic_hash_from_string$"
	TEST_NAME "Utility.BasicHashFromString"
	TEST_ARGS --filter "utility.basic_hash_from_string"
	BUILD_DEPENDS periapsis_honesty_tests
)

foreach(_test IN ITEMS
	"exports_zstring_view|ExportsZStringView"
	"nth_element|NthElement"
	"exports_polyfills|ExportsPolyfills"
)
	string(REPLACE "|" ";" _names "${_test}")
	list(GET _names 0 _honesty_name)
	list(GET _names 1 _ctest_name)
	discover_tests(COMMAND periapsis_honesty_tests
		DISCOVERY_ARGS list
		DISCOVERY_MATCH "^utility\\.${_honesty_name}$"
		TEST_NAME "Utility.${_ctest_name}"
		TEST_ARGS --filter "utility.${_honesty_name}"
		BUILD_DEPENDS periapsis_honesty_tests
	)
endforeach()

foreach(_test IN ITEMS
	"zstring_view|preserves_null_termination|ZStringView.PreservesNullTermination"
	"zstring_view|remove_prefix_preserves_terminator|ZStringView.RemovePrefixPreservesTerminator"
	"function_ref|invokes_lambda|FunctionRef.InvokesLambda"
	"function_ref|invokes_free_function|FunctionRef.InvokesFreeFunction"
	"function_ref|invokes_nontype_bound_member|FunctionRef.InvokesNontypeBoundMember"
	"inplace_vector|push_back_within_capacity|InplaceVector.PushBackWithinCapacity"
	"inplace_vector|try_push_back_fails_when_full|InplaceVector.TryPushBackFailsWhenFull"
	"inplace_vector|constinit_storage|InplaceVector.ConstinitStorage"
	"inplace_string|from_literal|InplaceString.FromLiteral"
	"inplace_string|from_string_view|InplaceString.FromStringView"
	"inplace_string|from_string_view_at_capacity|InplaceString.FromStringViewAtCapacity"
	"inplace_string|empty|InplaceString.Empty"
	"type_traits|minimal_unsigned_type_boundaries|TypeTraits.MinimalUnsignedType_Boundaries"
	"type_traits|minimal_signed_type_boundaries|TypeTraits.MinimalSignedType_Boundaries"
	"type_traits|minimal_integer_type_backward_compatibility|TypeTraits.MinimalIntegerType_BackwardCompatibility"
	"statistics_count|empty_count|StatisticsCount.EmptyCount"
	"statistics_count|single_sample|StatisticsCount.SingleSample"
	"statistics_count|multiple_samples|StatisticsCount.MultipleSamples"
	"statistics_count|reset|StatisticsCount.Reset"
	"statistics_sum|empty_sum|StatisticsSum.EmptySum"
	"statistics_sum|single_sample|StatisticsSum.SingleSample"
	"statistics_sum|multiple_samples|StatisticsSum.MultipleSamples"
	"statistics_sum|integer_samples|StatisticsSum.IntegerSamples"
	"statistics_min_max|empty_min|StatisticsMinMax.EmptyMin"
	"statistics_min_max|empty_max|StatisticsMinMax.EmptyMax"
	"statistics_min_max|single_sample_min|StatisticsMinMax.SingleSampleMin"
	"statistics_min_max|multiple_samples_min|StatisticsMinMax.MultipleSamplesMin"
	"statistics_min_max|multiple_samples_max|StatisticsMinMax.MultipleSamplesMax"
	"statistics_min_max|min_max_combined|StatisticsMinMax.MinMaxCombined"
	"statistics_min_max|result_or_default|StatisticsMinMax.ResultOrDefault"
	"statistics_mean|empty_mean|StatisticsMean.EmptyMean"
	"statistics_mean|single_sample|StatisticsMean.SingleSample"
	"statistics_mean|two_samples|StatisticsMean.TwoSamples"
	"statistics_mean|multiple_samples|StatisticsMean.MultipleSamples"
	"statistics_mean|integer_samples|StatisticsMean.IntegerSamples"
	"statistics_variance|empty_variance|StatisticsVariance.EmptyVariance"
	"statistics_variance|single_sample_variance|StatisticsVariance.SingleSampleVariance"
	"statistics_variance|two_samples_variance|StatisticsVariance.TwoSamplesVariance"
	"statistics_variance|population_variance|StatisticsVariance.PopulationVariance"
	"statistics_variance|known_dataset|StatisticsVariance.KnownDataset"
	"statistics_variance|std_dev|StatisticsVariance.StdDev"
	"statistics_variance|variance_tracks_mean|StatisticsVariance.VarianceTracksMean"
	"statistics_composite|basic_stats|StatisticsComposite.BasicStats"
	"statistics_composite|has_feature|StatisticsComposite.HasFeature"
	"statistics_composite|basic_stats_alias|StatisticsComposite.BasicStatsAlias"
	"statistics_weighted|weighted_sum|StatisticsWeighted.WeightedSum"
	"statistics_weighted|weighted_mean|StatisticsWeighted.WeightedMean"
	"statistics_weighted|mixed_weighted_unweighted|StatisticsWeighted.MixedWeightedUnweighted"
	"statistics_rolling|rolling_mean_partial_window|StatisticsRolling.RollingMeanPartialWindow"
	"statistics_rolling|rolling_mean_full_window|StatisticsRolling.RollingMeanFullWindow"
	"statistics_rolling|window_full_check|StatisticsRolling.WindowFullCheck"
	"statistics_rolling|rolling_variance|StatisticsRolling.RollingVariance"
	"statistics_query|extract_functions|StatisticsQuery.ExtractFunctions"
	"statistics_query|std_dev_extract|StatisticsQuery.StdDevExtract"
	"statistics_query|range_function|StatisticsQuery.RangeFunction"
	"statistics_query|coefficient_of_variation|StatisticsQuery.CoefficientOfVariation"
	"statistics_reset|reset_all_features|StatisticsReset.ResetAllFeatures"
	"statistics_reset|accumulate_after_reset|StatisticsReset.AccumulateAfterReset"
	"statistics_moment|first_moment_equals_mean|StatisticsMoment.FirstMomentEqualsMean"
	"statistics_moment|second_moment|StatisticsMoment.SecondMoment"
	"statistics_percentile|empty_percentile|StatisticsPercentile.EmptyPercentile"
	"statistics_percentile|single_sample|StatisticsPercentile.SingleSample"
	"statistics_percentile|two_samples|StatisticsPercentile.TwoSamples"
	"statistics_percentile|five_samples_median|StatisticsPercentile.FiveSamplesMedian"
	"statistics_percentile|median_alias|StatisticsPercentile.MedianAlias"
	"statistics_percentile|larger_dataset|StatisticsPercentile.LargerDataset"
	"statistics_percentile|percentile25|StatisticsPercentile.Percentile25"
	"statistics_percentile|percentile75|StatisticsPercentile.Percentile75"
	"statistics_percentile|percentile0|StatisticsPercentile.Percentile0"
	"statistics_percentile|percentile100|StatisticsPercentile.Percentile100"
	"statistics_percentile|gaussian_distribution|StatisticsPercentile.GaussianDistribution"
	"statistics_percentile|median_stats_alias|StatisticsPercentile.MedianStatsAlias"
	"statistics_percentile|quartile_stats_alias|StatisticsPercentile.QuartileStatsAlias"
	"statistics_percentile|reversed_input|StatisticsPercentile.ReversedInput"
	"statistics_percentile|constant_values|StatisticsPercentile.ConstantValues"
	"math_mat3|default_construction_identity|MathMat3.DefaultConstructionIdentity"
	"math_mat3|diagonal_construction|MathMat3.DiagonalConstruction"
	"math_mat3|column_construction|MathMat3.ColumnConstruction"
	"math_mat3|row_extraction|MathMat3.RowExtraction"
	"math_mat3|matrix_addition|MathMat3.MatrixAddition"
	"math_mat3|scalar_multiplication|MathMat3.ScalarMultiplication"
	"math_mat3|matrix_vector_multiplication|MathMat3.MatrixVectorMultiplication"
	"math_mat3|matrix_matrix_multiplication_identity|MathMat3.MatrixMatrixMultiplicationIdentity"
	"math_mat3|transpose|MathMat3.Transpose"
	"math_mat3|determinant|MathMat3.Determinant"
	"math_mat3|inverse|MathMat3.Inverse"
	"math_mat4|default_construction_identity|MathMat4.DefaultConstructionIdentity"
	"math_mat4|construct_from_mat3|MathMat4.ConstructFromMat3"
	"math_mat4|upper3x3_extraction|MathMat4.Upper3x3Extraction"
	"math_mat4|translation_matrix|MathMat4.TranslationMatrix"
	"math_mat4|scale_matrix|MathMat4.ScaleMatrix"
	"math_mat4|matrix_vector_multiplication|MathMat4.MatrixVectorMultiplication"
	"math_mat4|matrix_matrix_multiplication|MathMat4.MatrixMatrixMultiplication"
	"math_mat4|determinant_identity|MathMat4.DeterminantIdentity"
	"math_mat4|inverse_diagonal|MathMat4.InverseDiagonal"
	"math_mat4|alignment|MathMat4.Alignment"
	"math_vec2|default_construction|MathVec2.DefaultConstruction"
	"math_vec2|scalar_broadcast|MathVec2.ScalarBroadcast"
	"math_vec2|component_construction|MathVec2.ComponentConstruction"
	"math_vec2|type_conversion|MathVec2.TypeConversion"
	"math_vec2|array_access|MathVec2.ArrayAccess"
	"math_vec2|size|MathVec2.Size"
	"math_vec2|addition|MathVec2.Addition"
	"math_vec2|subtraction|MathVec2.Subtraction"
	"math_vec2|multiplication|MathVec2.Multiplication"
	"math_vec2|scalar_multiplication|MathVec2.ScalarMultiplication"
	"math_vec2|negation|MathVec2.Negation"
	"math_vec2|dot_product|MathVec2.DotProduct"
	"math_vec2|length_squared|MathVec2.LengthSquared"
	"math_vec2|length|MathVec2.Length"
	"math_vec2|normalize|MathVec2.Normalize"
	"math_vec2|lerp|MathVec2.Lerp"
	"math_vec2|min_max|MathVec2.MinMax"
	"math_vec2|equality|MathVec2.Equality"
	"math_vec3|default_construction|MathVec3.DefaultConstruction"
	"math_vec3|scalar_broadcast|MathVec3.ScalarBroadcast"
	"math_vec3|component_construction|MathVec3.ComponentConstruction"
	"math_vec3|vec2_z_construction|MathVec3.Vec2ZConstruction"
	"math_vec3|swizzle_xy|MathVec3.SwizzleXY"
	"math_vec3|swizzle_xz|MathVec3.SwizzleXZ"
	"math_vec3|size|MathVec3.Size"
	"math_vec3|alignment|MathVec3.Alignment"
	"math_vec3|dot_product|MathVec3.DotProduct"
	"math_vec3|cross_product|MathVec3.CrossProduct"
	"math_vec3|length|MathVec3.Length"
	"math_vec3|normalize|MathVec3.Normalize"
	"math_vec3|reflect|MathVec3.Reflect"
	"math_vec3|lerp|MathVec3.Lerp"
	"math_vec3|clamp|MathVec3.Clamp"
	"math_vec3|equality|MathVec3.Equality"
	"math_vec4|default_construction|MathVec4.DefaultConstruction"
	"math_vec4|scalar_broadcast|MathVec4.ScalarBroadcast"
	"math_vec4|component_construction|MathVec4.ComponentConstruction"
	"math_vec4|vec3_w_construction|MathVec4.Vec3WConstruction"
	"math_vec4|vec2_vec2_construction|MathVec4.Vec2Vec2Construction"
	"math_vec4|swizzle_xyz|MathVec4.SwizzleXYZ"
	"math_vec4|swizzle_zw|MathVec4.SwizzleZW"
	"math_vec4|size|MathVec4.Size"
	"math_vec4|alignment|MathVec4.Alignment"
	"math_vec4|dot_product|MathVec4.DotProduct"
	"math_vec4|length|MathVec4.Length"
	"math_vec4|lerp|MathVec4.Lerp"
	"math_vec4|equality|MathVec4.Equality"
	"math_int_vectors|ivec2_operations|MathIntVectors.Ivec2Operations"
	"math_int_vectors|uvec3_operations|MathIntVectors.Uvec3Operations"
	"math_int_vectors|uvec4_alignment|MathIntVectors.Uvec4Alignment"
	"math_int_vectors|integer_dot_product|MathIntVectors.IntegerDotProduct"
	"math_distance|vec2_distance|MathDistance.Vec2Distance"
	"math_distance|vec3_distance|MathDistance.Vec3Distance"
	"math_ray|default_construction|MathRay.DefaultConstruction"
	"math_ray|construction|MathRay.Construction"
	"math_ray|point_at|MathRay.PointAt"
	"math_plane|normal_distance_storage|MathPlane.NormalDistanceStorage"
	"math_plane|point_normal_storage|MathPlane.PointNormalStorage"
	"math_plane|coefficients_storage|MathPlane.CoefficientsStorage"
	"math_plane|signed_distance_above|MathPlane.SignedDistanceAbove"
	"math_plane|signed_distance_below|MathPlane.SignedDistanceBelow"
	"math_plane|project_point|MathPlane.ProjectPoint"
	"math_plane|ray_intersection|MathPlane.RayIntersection"
	"math_plane|ray_parallel_no_intersection|MathPlane.RayParallelNoIntersection"
	"math_plane|storage_conversion|MathPlane.StorageConversion"
	"math_aabb|minmax_construction|MathAABB.MinmaxConstruction"
	"math_aabb|minmax_center_extents|MathAABB.MinmaxCenterExtents"
	"math_aabb|center_extents_construction|MathAABB.CenterExtentsConstruction"
	"math_aabb|contains_point_inside|MathAABB.ContainsPointInside"
	"math_aabb|contains_point_outside|MathAABB.ContainsPointOutside"
	"math_aabb|contains_center_extents_inside|MathAABB.ContainsCenterExtentsInside"
	"math_aabb|intersects_aabb_overlap|MathAABB.IntersectsAABBOverlap"
	"math_aabb|intersects_aabb_no_overlap|MathAABB.IntersectsAABBNoOverlap"
	"math_aabb|intersects_center_extents|MathAABB.IntersectsCenterExtents"
	"math_aabb|ray_intersection_hit|MathAABB.RayIntersectionHit"
	"math_aabb|ray_intersection_miss|MathAABB.RayIntersectionMiss"
	"math_aabb|merge_aab_bs|MathAABB.MergeAABBs"
	"math_aabb|expand_with_point|MathAABB.ExpandWithPoint"
	"math_aabb|surface_area|MathAABB.SurfaceArea"
	"math_aabb|volume|MathAABB.Volume"
	"math_aabb|storage_conversion|MathAABB.StorageConversion"
	"math_quat|default_construction_identity|MathQuat.DefaultConstructionIdentity"
	"math_quat|component_construction|MathQuat.ComponentConstruction"
	"math_quat|scalar_vector_construction|MathQuat.ScalarVectorConstruction"
	"math_quat|vector_part|MathQuat.VectorPart"
	"math_quat|scalar_part|MathQuat.ScalarPart"
	"math_quat|dot_product|MathQuat.DotProduct"
	"math_quat|length_identity|MathQuat.LengthIdentity"
	"math_quat|conjugate|MathQuat.Conjugate"
	"math_quat|multiplication_identity|MathQuat.MultiplicationIdentity"
	"math_quat|rotate_vector_identity|MathQuat.RotateVectorIdentity"
	"math_quat|nlerp|MathQuat.Nlerp"
	"math_quat|alignment|MathQuat.Alignment"
	"math_quat|axis_angle_construction|MathQuat.AxisAngleConstruction"
	"math_quat|matrix_roundtrip|MathQuat.MatrixRoundtrip"
	"math_quat|slerp_endpoints|MathQuat.SlerpEndpoints"
)
	string(REPLACE "|" ";" _names "${_test}")
	list(GET _names 0 _suite)
	list(GET _names 1 _honesty_name)
	list(GET _names 2 _ctest_name)
	discover_tests(COMMAND periapsis_honesty_tests
		DISCOVERY_ARGS list
		DISCOVERY_MATCH "^${_suite}\\.${_honesty_name}$"
		TEST_NAME "${_ctest_name}"
		TEST_ARGS --filter "${_suite}.${_honesty_name}"
		BUILD_DEPENDS periapsis_honesty_tests
	)
endforeach()
