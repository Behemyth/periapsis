import std;
import synodic.honesty.test;
import synodic.periapsis;

using namespace honesty::test;
using namespace honesty::test::literals;
using namespace peri::math;

namespace
{
	template<std::floating_point T>
	bool ApproxEqual(T a, T b, T epsilon = T {0.0001})
	{
		return std::abs(a - b) < epsilon;
	}

	// ============================================================================
	// Ray Tests
	// ============================================================================

	Suite MATH_RAY(
		"math_ray",
		[]() -> Generator
		{
			co_yield "default_construction"_test = [](const Requirements&)
			{
				constexpr Ray<float> r;
				static_assert(r.origin == Vec3<float> {});
				static_assert(r.direction.z == -1.0f);	// Default looks down -Z
			};
			co_yield "construction"_test = [](const Requirements&)
			{
				constexpr Ray r {
					Vec3 {1.0f, 2.0f, 3.0f},
					Vec3 {0.0f, 1.0f, 0.0f}
				   };
				static_assert(r.origin.x == 1.0f);
				static_assert(r.direction.y == 1.0f);
			};
			co_yield "point_at"_test = [](const Requirements&)
			{
				constexpr Ray r {
					Vec3 {0.0f, 0.0f, 0.0f},
					Vec3 {1.0f, 0.0f, 0.0f}
				   };
				constexpr Vec3<float> p = r.At(5.0f);
				static_assert(p.x == 5.0f);
				static_assert(p.y == 0.0f);
				static_assert(p.z == 0.0f);
			};
		}
	);

	Suite MATH_PLANE(
		"math_plane",
		[]() -> Generator
		{
			co_yield "normal_distance_storage"_test = [](const Requirements&)
			{
				constexpr NormalPlane<float> p {
					Vec3<float> {0.0f, 1.0f, 0.0f},
					5.0f
				};
				static_assert(p.Normal().y == 1.0f);
				static_assert(p.Distance() == 5.0f);
			};
			co_yield "point_normal_storage"_test = [](const Requirements&)
			{
				constexpr PointPlane<float> p {
					Vec3<float> {0.0f, 5.0f, 0.0f},
					Vec3<float> {0.0f, 1.0f, 0.0f}
				  };
				static_assert(p.Normal().y == 1.0f);
				static_assert(p.Distance() == 5.0f);
			};
			co_yield "coefficients_storage"_test = [](const Requirements&)
			{
				// Plane: y = 5, or 0x + 1y + 0z - 5 = 0
				constexpr CoeffsPlane<float> p {0.0f, 1.0f, 0.0f, -5.0f};
				static_assert(p.Normal().y == 1.0f);
				static_assert(p.Distance() == 5.0f);
			};
			co_yield "signed_distance_above"_test = [](const Requirements&)
			{
				constexpr NormalPlane<float> p {
					Vec3<float> {0.0f, 1.0f, 0.0f},
					0.0f
				};	// y = 0 plane
				constexpr Vec3<float> point {0.0f, 3.0f, 0.0f};	 // Above plane
				constexpr float d = SignedDistance(p, point);
				static_assert(d == 3.0f);
			};
			co_yield "signed_distance_below"_test = [](const Requirements&)
			{
				constexpr NormalPlane<float> p {
					Vec3<float> {0.0f, 1.0f, 0.0f},
					0.0f
				};	// y = 0 plane
				constexpr Vec3<float> point {0.0f, -2.0f, 0.0f};  // Below plane
				constexpr float d = SignedDistance(p, point);
				static_assert(d == -2.0f);
			};
			co_yield "project_point"_test = [](const Requirements&)
			{
				constexpr NormalPlane<float> p {
					Vec3<float> {0.0f, 1.0f, 0.0f},
					0.0f
				};	// y = 0 plane
				constexpr Vec3<float> point {5.0f, 10.0f, 3.0f};
				constexpr Vec3<float> projected = Project(p, point);
				static_assert(projected.x == 5.0f);
				static_assert(projected.y == 0.0f);
				static_assert(projected.z == 3.0f);
			};
			co_yield "ray_intersection"_test = [](const Requirements& requirements)
			{
				NormalPlane<float> p {
					Vec3<float> {0.0f, 1.0f, 0.0f},
					0.0f
				};	// y = 0 plane
				Ray<float> r {
					Vec3<float> {0.0f, 5.0f,	 0.0f},
					Vec3<float> {0.0f, -1.0f, 0.0f}
				   };  // Pointing down

				auto t = Intersects(p, r);
				requirements.Expect(t.has_value());
				requirements.Expect(ApproxEqual(t.value(), 5.0f));
			};
			co_yield "ray_parallel_no_intersection"_test = [](const Requirements& requirements)
			{
				NormalPlane<float> p {
					Vec3<float> {0.0f, 1.0f, 0.0f},
					0.0f
				};	// y = 0 plane
				Ray<float> r {
					Vec3<float> {0.0f, 5.0f, 0.0f},
					Vec3<float> {1.0f, 0.0f, 0.0f}
				  };  // Parallel

				auto t = Intersects(p, r);
				requirements.Expect(!(t.has_value()));
			};
			co_yield "storage_conversion"_test = [](const Requirements&)
			{
				constexpr NormalPlane<float> p1 {
					Vec3<float> {0.0f, 1.0f, 0.0f},
					5.0f
				};
				constexpr auto p2 = p1.As<PlaneCoefficients<float>>();
				static_assert(p2.Normal().y == 1.0f);
				static_assert(p2.Distance() == 5.0f);
			};
		}
	);

	Suite MATH_AABB(
		"math_aabb",
		[]() -> Generator
		{
			co_yield "minmax_construction"_test = [](const Requirements&)
			{
				constexpr BoundsAABB<float> box {
					Vec3<float> {-1.0f, -1.0f, -1.0f},
					Vec3<float> {1.0f,  1.0f,	 1.0f }
				  };
				static_assert(box.Min().x == -1.0f);
				static_assert(box.Max().x == 1.0f);
			};
			co_yield "minmax_center_extents"_test = [](const Requirements&)
			{
				constexpr BoundsAABB<float> box {
					Vec3<float> {-1.0f, -1.0f, -1.0f},
					Vec3<float> {1.0f,  1.0f,	 1.0f }
				  };
				constexpr Vec3<float> c = box.Center();
				constexpr Vec3<float> e = box.Extents();
				static_assert(c.x == 0.0f);
				static_assert(c.y == 0.0f);
				static_assert(c.z == 0.0f);
				static_assert(e.x == 1.0f);
				static_assert(e.y == 1.0f);
				static_assert(e.z == 1.0f);
			};
			co_yield "center_extents_construction"_test = [](const Requirements&)
			{
				constexpr CenterAABB<float> box {
					Vec3<float> {0.0f, 0.0f, 0.0f},
					Vec3<float> {2.0f, 2.0f, 2.0f}
				  };
				static_assert(box.Center().x == 0.0f);
				static_assert(box.Extents().x == 2.0f);
				static_assert(box.Min().x == -2.0f);
				static_assert(box.Max().x == 2.0f);
			};
			co_yield "contains_point_inside"_test = [](const Requirements&)
			{
				constexpr BoundsAABB<float> box {
					Vec3<float> {-1.0f, -1.0f, -1.0f},
					Vec3<float> {1.0f,  1.0f,	 1.0f }
				  };
				constexpr Vec3<float> point {0.0f, 0.0f, 0.0f};
				static_assert(Contains(box, point));
			};
			co_yield "contains_point_outside"_test = [](const Requirements&)
			{
				constexpr BoundsAABB<float> box {
					Vec3<float> {-1.0f, -1.0f, -1.0f},
					Vec3<float> {1.0f,  1.0f,	 1.0f }
				  };
				constexpr Vec3<float> point {5.0f, 0.0f, 0.0f};
				static_assert(!Contains(box, point));
			};
			co_yield "contains_center_extents_inside"_test = [](const Requirements& requirements)
			{
				CenterAABB<float> box {
					Vec3<float> {0.0f, 0.0f, 0.0f},
					Vec3<float> {1.0f, 1.0f, 1.0f}
				  };
				Vec3<float> point {0.5f, 0.5f, 0.5f};
				requirements.Expect(Contains(box, point));
			};
			co_yield "intersects_aabb_overlap"_test = [](const Requirements&)
			{
				constexpr BoundsAABB<float> a {
					Vec3<float> {0.0f, 0.0f, 0.0f},
					Vec3<float> {2.0f, 2.0f, 2.0f}
				  };
				constexpr BoundsAABB<float> b {
					Vec3<float> {1.0f, 1.0f, 1.0f},
					Vec3<float> {3.0f, 3.0f, 3.0f}
				  };
				static_assert(Intersects(a, b));
			};
			co_yield "intersects_aabb_no_overlap"_test = [](const Requirements&)
			{
				constexpr BoundsAABB<float> a {
					Vec3<float> {0.0f, 0.0f, 0.0f},
					Vec3<float> {1.0f, 1.0f, 1.0f}
				  };
				constexpr BoundsAABB<float> b {
					Vec3<float> {5.0f, 5.0f, 5.0f},
					Vec3<float> {6.0f, 6.0f, 6.0f}
				  };
				static_assert(!Intersects(a, b));
			};
			co_yield "intersects_center_extents"_test = [](const Requirements& requirements)
			{
				CenterAABB<float> a {
					Vec3<float> {0.0f, 0.0f, 0.0f},
					Vec3<float> {1.0f, 1.0f, 1.0f}
				  };
				CenterAABB<float> b {
					Vec3<float> {1.5f, 0.0f, 0.0f},
					Vec3<float> {1.0f, 1.0f, 1.0f}
				  };
				requirements.Expect(Intersects(a, b));	// Overlap on X axis
			};
			co_yield "ray_intersection_hit"_test = [](const Requirements& requirements)
			{
				BoundsAABB<float> box {
					Vec3<float> {-1.0f, -1.0f, -1.0f},
					Vec3<float> {1.0f,  1.0f,	 1.0f }
				  };
				Ray<float> r {
					Vec3<float> {-5.0f, 0.0f, 0.0f},
					Vec3<float> {1.0f,  0.0f, 0.0f}
				  };

				auto t = Intersects(box, r);
				requirements.Expect(t.has_value());
				requirements.Expect(ApproxEqual(t.value(), 4.0f));	// Hit at x = -1
			};
			co_yield "ray_intersection_miss"_test = [](const Requirements& requirements)
			{
				BoundsAABB<float> box {
					Vec3<float> {-1.0f, -1.0f, -1.0f},
					Vec3<float> {1.0f,  1.0f,	 1.0f }
				  };
				Ray<float> r {
					Vec3<float> {-5.0f, 5.0f, 0.0f},
					Vec3<float> {1.0f,  0.0f, 0.0f}
				  };  // Above box

				auto t = Intersects(box, r);
				requirements.Expect(!(t.has_value()));
			};
			co_yield "merge_aab_bs"_test = [](const Requirements&)
			{
				constexpr BoundsAABB<float> a {
					Vec3<float> {0.0f, 0.0f, 0.0f},
					Vec3<float> {1.0f, 1.0f, 1.0f}
				  };
				constexpr BoundsAABB<float> b {
					Vec3<float> {2.0f, 2.0f, 2.0f},
					Vec3<float> {3.0f, 3.0f, 3.0f}
				  };
				constexpr BoundsAABB<float> merged = Merge(a, b);
				static_assert(merged.Min().x == 0.0f);
				static_assert(merged.Max().x == 3.0f);
			};
			co_yield "expand_with_point"_test = [](const Requirements&)
			{
				constexpr BoundsAABB<float> box {
					Vec3<float> {0.0f, 0.0f, 0.0f},
					Vec3<float> {1.0f, 1.0f, 1.0f}
				  };
				constexpr Vec3<float> point {5.0f, -2.0f, 3.0f};
				constexpr BoundsAABB<float> expanded = Expand(box, point);
				static_assert(expanded.Max().x == 5.0f);
				static_assert(expanded.Min().y == -2.0f);
				static_assert(expanded.Max().z == 3.0f);
			};
			co_yield "surface_area"_test = [](const Requirements&)
			{
				// Unit cube: 6 faces * 1 * 1 = 6
				constexpr BoundsAABB<float> box {
					Vec3<float> {0.0f, 0.0f, 0.0f},
					Vec3<float> {1.0f, 1.0f, 1.0f}
				  };
				constexpr float area = SurfaceArea(box);
				static_assert(area == 6.0f);
			};
			co_yield "volume"_test = [](const Requirements&)
			{
				constexpr BoundsAABB<float> box {
					Vec3<float> {0.0f, 0.0f, 0.0f},
					Vec3<float> {2.0f, 3.0f, 4.0f}
				  };
				constexpr float vol = Volume(box);
				static_assert(vol == 24.0f);  // 2 * 3 * 4
			};
			co_yield "storage_conversion"_test = [](const Requirements&)
			{
				constexpr BoundsAABB<float> box1 {
					Vec3<float> {-1.0f, -1.0f, -1.0f},
					Vec3<float> {1.0f,  1.0f,	 1.0f }
				  };
				constexpr auto box2 = box1.As<AABBCenterExtents<float>>();
				static_assert(box2.Center().x == 0.0f);
				static_assert(box2.Extents().x == 1.0f);
			};
		}
	);

	SuiteRegistrar math_rayRegistrar(MATH_RAY);
	SuiteRegistrar math_planeRegistrar(MATH_PLANE);
	SuiteRegistrar math_aabbRegistrar(MATH_AABB);
}
