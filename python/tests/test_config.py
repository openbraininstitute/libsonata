import json
import os
import unittest

from libsonata import (
    CircuitConfig,
    CircuitConfigStatus,
    SimulationConfig,
    SonataError,
    SimulatorType,
)


PATH = os.path.join(os.path.dirname(os.path.realpath(__file__)),
                    '../../tests/data')


class TestCircuitConfig(unittest.TestCase):
    def setUp(self):
        self.config = CircuitConfig.from_file(os.path.join(PATH, 'config/circuit_config.json'))

    def test_basic(self):
        self.assertEqual(self.config.node_sets_path,
                         os.path.abspath(os.path.join(PATH, 'config/node_sets.json')))

        self.assertEqual(self.config.node_populations,
                         {'nodes-A', 'nodes-B'})
        self.assertEqual(self.config.node_population('nodes-A').name, 'nodes-A')

        self.assertEqual(self.config.edge_populations,
                         {'edges-AB', 'edges-AC'})
        self.assertEqual(self.config.edge_population('edges-AB').name, 'edges-AB')

        self.assertEqual(self.config.edge_population('edges-AB').name, 'edges-AB')

        self.assertEqual(self.config.config_status, CircuitConfigStatus.complete)

        self.assertEqual(self.config.target_simulator, SimulatorType.CORENEURON)

        #default to NEURON when missing `target_simulator`
        contents = json.loads(self.config.expanded_json)
        del contents["target_simulator"]
        config = CircuitConfig(json.dumps(contents), './')
        self.assertEqual(config.target_simulator, SimulatorType.NEURON)

    def test_expanded_json(self):
        config = json.loads(self.config.expanded_json)
        self.assertEqual(config['components']['biophysical_neuron_models_dir'],
                         'biophysical_neuron_models')

        nodes = config['networks']['nodes'][0]
        self.assertEqual(nodes['populations']["nodes-A"]["alternate_morphologies"], {})
        self.assertEqual(nodes['node_types_file'], None)
        self.assertEqual(nodes['nodes_file'], '../nodes1.h5')

    def test_spatial_directories(self):
        self.assertEqual(self.config.node_population_properties('nodes-A')
                        .spatial_segment_index_dir, '')
        self.assertTrue(self.config.node_population_properties('nodes-B')
                        .spatial_segment_index_dir.endswith('spatial_segment_index_dir'))

        self.assertEqual(self.config.edge_population_properties('edges-AB')
                        .spatial_synapse_index_dir, '')
        self.assertTrue(self.config.edge_population_properties('edges-AC')
                        .spatial_synapse_index_dir.endswith('spatial_synapse_index_dir'))

    def test_get_population_properties(self):
        node_prop = self.config.node_population_properties('nodes-A')
        self.assertEqual(node_prop.type, 'biophysical')
        self.assertTrue(node_prop.morphologies_dir.endswith('morphologies'))
        self.assertTrue(node_prop.biophysical_neuron_models_dir.endswith('biophysical_neuron_models'))
        self.assertEqual(node_prop.alternate_morphology_formats, {})
        self.assertTrue(node_prop.mechanisms_dir.endswith('mechanisms_dir'))
        self.assertTrue(node_prop.mechanisms_dir.startswith("/"))
        self.assertTrue(node_prop.models_dir.endswith('/models_dir'))

        self.assertEqual(node_prop.types_path, '')
        self.assertTrue(node_prop.elements_path.endswith('tests/data/nodes1.h5'))

        edge_prop = self.config.edge_population_properties('edges-AC')
        self.assertEqual(edge_prop.type, 'chemical')
        self.assertTrue(edge_prop.morphologies_dir.endswith('morphologies'))
        self.assertTrue(edge_prop.biophysical_neuron_models_dir.endswith('biophysical_neuron_models'))
        self.assertEqual(edge_prop.alternate_morphology_formats, {})

        self.assertEqual(edge_prop.types_path, '')
        self.assertTrue(edge_prop.elements_path.endswith('tests/data/edges1.h5'))
        self.assertTrue(edge_prop.spine_morphologies_dir.endswith('spine_morphologies_dir_edges-AC'))
        self.assertTrue(edge_prop.models_dir.endswith('/models_dir_edges-AC'))

        edge_prop = self.config.edge_population_properties('edges-AB')
        self.assertTrue(edge_prop.spine_morphologies_dir.endswith('spine_morphologies_dir_component'))
        self.assertTrue(edge_prop.models_dir.endswith('/models_dir'))

    def test_partial(self):
        contents = { "metadata": { "status": "NOT A TYPE" }, }
        self.assertRaises(SonataError, CircuitConfig, json.dumps(contents), PATH)

        contents = { "metadata": { "status": "partial" }, }
        cc = CircuitConfig(json.dumps(contents), PATH)
        self.assertEqual(cc.config_status, CircuitConfigStatus.partial)
        self.assertEqual(cc.node_populations, set())
        self.assertEqual(cc.edge_populations, set())

        contents = {
            "metadata": { "status": "partial" },
            "networks-mispelled": { },
            }
        cc = CircuitConfig(json.dumps(contents), PATH)
        self.assertEqual(cc.config_status, CircuitConfigStatus.partial)
        self.assertEqual(cc.node_populations, set())
        self.assertEqual(cc.edge_populations, set())

        contents = {
            "metadata": { "status": "partial" },
            "components": {
                "morphologies_dir": "some/morph/dir",
                },
            "networks": {
                "nodes": [],
                # Note: Missing "edges": []
                },
            }
        cc = CircuitConfig(json.dumps(contents), PATH)
        self.assertEqual(cc.config_status, CircuitConfigStatus.partial)
        self.assertEqual(cc.node_populations, set())
        self.assertEqual(cc.edge_populations, set())

        contents = {
            "metadata": { "status": "partial" },
            "components": {
                "morphologies_dir": "some/morph/dir",
                },
            "networks": {
                "nodes": [
                    {"nodes_file": "./nodes1.h5",
                     "populations": {
                         # nothing overridden; missing biophysical_neuron_models_dir
                         "nodes-A": { },
                         },
                     }],
                    # Note: Missing "edges": []
                }
            }
        cc = CircuitConfig(json.dumps(contents), PATH)
        prop = cc.node_population_properties('nodes-A')
        self.assertEqual(prop.alternate_morphology_formats, {})
        self.assertTrue(prop.morphologies_dir.endswith('some/morph/dir'))
        self.assertEqual(prop.biophysical_neuron_models_dir, '')
        self.assertEqual(cc.edge_populations, set())

    def test_biophysical_properties_raises(self):
        contents = {
            "manifest": {
                "$BASE_DIR": "./",
                },
            "components": {
                "morphologies_dir": "some/morph/dir",
            },
            "networks": {
                "nodes": [
                    {
                        "nodes_file": "$BASE_DIR/nodes1.h5",
                        "populations": {
                            "nodes-A": { }  # nothing overridden;
                                            # missing biophysical_neuron_models_dir
                        }
                    }],
                "edges": []
                }
            }
        self.assertRaises(SonataError, CircuitConfig, json.dumps(contents), PATH)

    def test_vasculature_properties(self):
        contents = {
            "manifest": {
                "$BASE_DIR": "./",
                },
            "components": {
                "vasculature_mesh": "$BASE_DIR/vasculature_mesh.h5",
            },
            "networks": {
                "nodes": [
                    {
                        "nodes_file": "$BASE_DIR/nodes1.h5",
                        "populations": {
                            "nodes-A": {
                                "type": "vasculature",
                                "vasculature_file": "$BASE_DIR/vasculature_file.h5",
                            }
                        }
                    }],
                "edges": []
                }
            }
        res = CircuitConfig(json.dumps(contents), PATH)
        properties = res.node_population_properties('nodes-A')
        assert properties.vasculature_file.endswith('tests/data/vasculature_file.h5')
        assert properties.vasculature_mesh.endswith('tests/data/vasculature_mesh.h5')

    def test_astrocyte_properties(self):
        contents = {
            "manifest": {
                "$BASE_DIR": "./",
                },
            "networks": {
                "nodes": [
                    {
                        "nodes_file": "$BASE_DIR/nodes1.h5",
                        "populations": {
                            "nodes-A": {
                                "type": "astrocyte",
                                "microdomains_file": "$BASE_DIR/microdomains_file.h5",
                            }
                        }
                    }],
                "edges": []
                }
            }
        res = CircuitConfig(json.dumps(contents), PATH)
        properties = res.node_population_properties('nodes-A')
        assert properties.microdomains_file.endswith('tests/data/microdomains_file.h5')

    def test_endfeet_properties(self):
        contents = {
            "manifest": { "$BASE_DIR": "./", },
            "networks": {
                "nodes": [],
                "edges": [
                  {
                    "edges_file": "$NETWORK_DIR/edges1.h5",
                    "populations": {
                      "edges-AB": {
                        "type": "endfoot",
                        "endfeet_meshes_file": "$BASE_DIR/meshes.h5"
                      }
                    }
                  }
                ]
                }
            }
        res = CircuitConfig(json.dumps(contents), PATH)
        properties = res.edge_population_properties('edges-AB')
        assert properties.endfeet_meshes_file.endswith('tests/data/meshes.h5')

    def test_nest_properties(self):
        contents = {
            "manifest": {"$BASE_DIR": "./"},
            "target_simulator": "NEST",
            "networks": {
                "nodes": [{
                    "nodes_file": "$BASE_DIR/nodes1.h5",
                    "populations": {
                        "nodes-A": {"type": "nest_point",
                                    "point_neuron_models_dir": "$BASE_DIR/templates/nodes-A"},
                        "nodes-B": {"type": "virtual"},
                    }
                }],
                "edges": [{
                    "edges_file": "$BASE_DIR/edges1.h5",
                    "populations": {
                        "edges-AB": {"type": "nest_chemical",
                                     "point_neuron_models_dir": "$BASE_DIR/templates/edges-AB"},
                    }
                }]
            }
        }
        res = CircuitConfig(json.dumps(contents), PATH)
        assert res.target_simulator == SimulatorType.NEST
        nodes = res.node_population_properties('nodes-A')
        assert nodes.type == 'nest_point'
        assert nodes.point_neuron_models_dir.endswith('tests/data/templates/nodes-A')
        assert res.node_population_properties('nodes-B').point_neuron_models_dir == ''
        edges = res.edge_population_properties('edges-AB')
        assert edges.point_neuron_models_dir.endswith('tests/data/templates/edges-AB')

    def test_nest_components_default(self):
        contents = {
            "manifest": {"$BASE_DIR": "./"},
            "target_simulator": "NEST",
            "components": {"point_neuron_models_dir": "$BASE_DIR/templates/default"},
            "networks": {
                "nodes": [{
                    "nodes_file": "$BASE_DIR/nodes1.h5",
                    "populations": {
                        "nodes-A": {"type": "nest_point"},
                        "nodes-B": {"type": "nest_point",
                                    "point_neuron_models_dir": "$BASE_DIR/templates/B"},
                    }
                }],
                "edges": [{
                    "edges_file": "$BASE_DIR/edges1.h5",
                    "populations": {"edges-AB": {"type": "nest_chemical"}}
                }]
            }
        }
        res = CircuitConfig(json.dumps(contents), PATH)
        nodes_a = res.node_population_properties('nodes-A')
        assert nodes_a.point_neuron_models_dir.endswith('tests/data/templates/default')
        nodes_b = res.node_population_properties('nodes-B')
        assert nodes_b.point_neuron_models_dir.endswith('tests/data/templates/B')
        edges = res.edge_population_properties('edges-AB')
        assert edges.point_neuron_models_dir.endswith('tests/data/templates/default')

    def test_nest_properties_raises(self):
        cases = (("nodes", "nest_point"), ("edges", "nest_chemical"))
        for kind, pop_type in cases:
            networks = {"nodes": [], "edges": []}
            networks[kind] = [{f"{kind}_file": f"$BASE_DIR/{kind}1.h5",
                               "populations": {"pop": {"type": pop_type}}}]
            contents = {"manifest": {"$BASE_DIR": "./"}, "networks": networks}
            # Without target_simulator NEST these are ordinary populations.
            CircuitConfig(json.dumps(contents), PATH)
            contents["target_simulator"] = "NEST"
            self.assertRaisesRegex(SonataError, "point_neuron_models_dir",
                                   CircuitConfig, json.dumps(contents), PATH)

    def test_nest_only_nest_types_are_accepted(self):
        # Only nest_point and virtual nodes, and nest_chemical edges, are NEST populations.
        # The directories the other types would need are set, so that no other check
        # stands in for the type check.
        node_types = ("point_neuron", "point_process", "biophysical", "vasculature",
                      "astrocyte", "nest_chemical", "nest_pointt")
        edge_types = ("chemical", "electrical", "synapse_astrocyte", "neuromodulatory",
                      "point_process", "endfoot", "nest_point", "nest_chemcial")
        cases = [("nodes", t, "'nest_point' or 'virtual'") for t in node_types]
        cases += [("edges", t, "'nest_chemical'") for t in edge_types]
        for kind, pop_type, expected in cases:
            networks = {"nodes": [], "edges": []}
            networks[kind] = [{f"{kind}_file": f"$BASE_DIR/{kind}1.h5",
                               "populations": {"pop": {"type": pop_type,
                                                       "point_neuron_models_dir": "$BASE_DIR/t"}}}]
            contents = {"manifest": {"$BASE_DIR": "./"},
                        "components": {"morphologies_dir": "$BASE_DIR/morphologies",
                                       "biophysical_neuron_models_dir": "$BASE_DIR/hoc"},
                        "networks": networks}
            self.assertRaisesRegex(SonataError,
                                   f"of type '{pop_type}' in a NEST circuit is not supported, "
                                   f"use {expected}",
                                   CircuitConfig,
                                   json.dumps({**contents, "target_simulator": "NEST"}), PATH)

    def test_nest_nodes_need_a_type(self):
        # an untyped node population has the default type, biophysical; the error names the
        # NEST types, not the missing 'morphologies_dir' of a biophysical population
        networks = {"nodes": [{"nodes_file": "$BASE_DIR/nodes1.h5",
                               "populations": {"pop": {"point_neuron_models_dir": "$BASE_DIR/t"}}}],
                    "edges": []}
        contents = {"manifest": {"$BASE_DIR": "./"}, "networks": networks,
                    "target_simulator": "NEST"}
        with self.assertRaises(SonataError) as ctx:
            CircuitConfig(json.dumps(contents), PATH)
        self.assertIn("use 'nest_point' or 'virtual'", str(ctx.exception))
        self.assertNotIn("morphologies_dir", str(ctx.exception))

    def test_nest_virtual_nodes_need_no_models_dir(self):
        networks = {"nodes": [{"nodes_file": "$BASE_DIR/nodes1.h5",
                               "populations": {"pop": {"type": "virtual"}}}],
                    "edges": []}
        contents = {"manifest": {"$BASE_DIR": "./"}, "networks": networks,
                    "target_simulator": "NEST"}
        CircuitConfig(json.dumps(contents), PATH)

    def test_nest_edges_need_a_type(self):
        # an untyped edge population has the default type, chemical
        networks = {"nodes": [],
                    "edges": [{"edges_file": "$BASE_DIR/edges1.h5",
                               "populations": {"pop": {"point_neuron_models_dir": "$BASE_DIR/t"}}}]}
        contents = {"manifest": {"$BASE_DIR": "./"}, "networks": networks,
                    "target_simulator": "NEST"}
        self.assertRaisesRegex(SonataError, "use 'nest_chemical'",
                               CircuitConfig, json.dumps(contents), PATH)

    def test_brian2_populations(self):
        # several brian2_point populations and a virtual one; the models directory is set
        # per population or comes from the components
        contents = {
            "manifest": {"$BASE_DIR": "./"},
            "target_simulator": "Brian2",
            "components": {"point_neuron_models_dir": "$BASE_DIR/models"},
            "networks": {
                "nodes": [{
                    "nodes_file": "$BASE_DIR/nodes1.h5",
                    "populations": {
                        "nodes-A": {"type": "brian2_point"},
                        "nodes-B": {"type": "brian2_point",
                                    "point_neuron_models_dir": "$BASE_DIR/models/B"},
                        "nodes-V": {"type": "virtual"},
                    }
                }],
                "edges": [{
                    "edges_file": "$BASE_DIR/edges1.h5",
                    "populations": {
                        "edges-AB": {"type": "brian2_synapse"},
                        "edges-VA": {"type": "brian2_synapse"},
                    }
                }]
            }
        }
        res = CircuitConfig(json.dumps(contents), PATH)
        assert res.target_simulator == SimulatorType.Brian2
        assert res.node_population_properties('nodes-A').point_neuron_models_dir.endswith(
            'tests/data/models')
        assert res.node_population_properties('nodes-B').point_neuron_models_dir.endswith(
            'tests/data/models/B')
        assert res.node_population_properties('nodes-V').type == 'virtual'
        assert res.edge_population_properties('edges-VA').point_neuron_models_dir.endswith(
            'tests/data/models')

    def test_brian2_properties_raises(self):
        cases = (("nodes", "brian2_point"), ("edges", "brian2_synapse"))
        for kind, pop_type in cases:
            networks = {"nodes": [], "edges": []}
            networks[kind] = [{f"{kind}_file": f"$BASE_DIR/{kind}1.h5",
                               "populations": {"pop": {"type": pop_type}}}]
            contents = {"manifest": {"$BASE_DIR": "./"}, "networks": networks}
            # Without target_simulator Brian2 these are ordinary populations.
            CircuitConfig(json.dumps(contents), PATH)
            contents["target_simulator"] = "Brian2"
            self.assertRaisesRegex(SonataError,
                                   f"of type '{pop_type}' in a Brian2 circuit does not define "
                                   "'point_neuron_models_dir'",
                                   CircuitConfig, json.dumps(contents), PATH)

    def test_brian2_only_brian2_types_are_accepted(self):
        node_types = ("point_neuron", "biophysical", "nest_point", "brian2_synapse")
        edge_types = ("chemical", "electrical", "nest_chemical", "brian2_point")
        cases = [("nodes", t, "'brian2_point' or 'virtual'") for t in node_types]
        cases += [("edges", t, "'brian2_synapse'") for t in edge_types]
        for kind, pop_type, expected in cases:
            networks = {"nodes": [], "edges": []}
            networks[kind] = [{f"{kind}_file": f"$BASE_DIR/{kind}1.h5",
                               "populations": {"pop": {"type": pop_type}}}]
            contents = {"manifest": {"$BASE_DIR": "./"},
                        "target_simulator": "Brian2",
                        "components": {"morphologies_dir": "$BASE_DIR/morphologies",
                                       "biophysical_neuron_models_dir": "$BASE_DIR/hoc",
                                       "point_neuron_models_dir": "$BASE_DIR/t"},
                        "networks": networks}
            self.assertRaisesRegex(SonataError,
                                   f"of type '{pop_type}' in a Brian2 circuit is not supported, "
                                   f"use {expected}",
                                   CircuitConfig, json.dumps(contents), PATH)

    def test_brian2_virtual_nodes_need_no_models_dir(self):
        networks = {"nodes": [{"nodes_file": "$BASE_DIR/nodes1.h5",
                               "populations": {"pop": {"type": "virtual"}}}],
                    "edges": []}
        contents = {"manifest": {"$BASE_DIR": "./"}, "networks": networks,
                    "target_simulator": "Brian2"}
        CircuitConfig(json.dumps(contents), PATH)

    def test_duplicate_population(self):
        # in nodes
        contents = {
            "manifest": {
                "$BASE_DIR": "./",
                },
            "components": {
                "biophysical_neuron_models_dir": "/biophysical_neuron_models",
                "morphologies_dir": "some/morph/dir",
            },
            "networks": {
                "nodes": [
                    {
                        "nodes_file": "$BASE_DIR/nodes1.h5",
                        "populations": { "nodes-A": { } }
                    },
                    {
                        "nodes_file": "$BASE_DIR/nodes1.h5",
                        "populations": { "nodes-A": { } }
                    }
                    ],
                "edges": [
                    ]
                }
            }
        self.assertRaises(SonataError, CircuitConfig, json.dumps(contents), PATH)

        # in edges
        contents = {
            "manifest": {
                "$BASE_DIR": "./",
                },
            "components": {
                "biophysical_neuron_models_dir": "/biophysical_neuron_models",
                "morphologies_dir": "some/morph/dir",
            },
            "networks": {
                "nodes": [
                    {
                        "nodes_file": "$BASE_DIR/nodes1.h5",
                        "populations": { "nodes-A": { } }
                    }
                    ],
                "edges": [
                    {
                        "edges_file": "$NETWORK_DIR/edges1.h5",
                        "edge_types_file": None,
                        "populations": { "edges-AB": {}, }
                    },
                    {
                        "edges_file": "$NETWORK_DIR/edges1.h5",
                        "edge_types_file": None,
                        "populations": { "edges-AB": {}, }
                    }
                    ]
                }
            }
        self.assertRaises(SonataError, CircuitConfig, json.dumps(contents), PATH)

    def test_shadowing_morphs(self):
        contents = {
            "manifest": {
                "$BASE_DIR": "./",
                },
            "components": {
                "biophysical_neuron_models_dir": "/biophysical_neuron_models",
                "point_neuron_models_dir": "/point_neuron_models",
                "alternate_morphologies": {
                    "h5v1": "/morphologies/h5"
                    }
                },
            "networks": {
                "nodes": [
                    {
                        "nodes_file": "$BASE_DIR/nodes1.h5",
                        "populations": {
                            "nodes-A": {
                                "morphologies_dir": "/my/custom/morphologies/dir"
                                }
                            }
                        }
                    ],
                "edges": []
                }
            }
        cc = CircuitConfig(json.dumps(contents), PATH)
        pp = cc.node_population_properties('nodes-A')
        assert pp.alternate_morphology_formats == {'h5v1': '/morphologies/h5'}
        assert pp.biophysical_neuron_models_dir == "/biophysical_neuron_models"
        assert pp.point_neuron_models_dir == "/point_neuron_models"
        assert pp.morphologies_dir == "/my/custom/morphologies/dir"
        assert pp.alternate_morphology_formats == {'h5v1': '/morphologies/h5'}

        contents = {
            "manifest": {
                "$BASE_DIR": "./",
                },
            "networks": {
                "nodes": [
                    {
                        "nodes_file": "$BASE_DIR/nodes1.h5",
                        "populations": {
                            "nodes-A": {
                                "biophysical_neuron_models_dir": "/some/dir",
                                "morphologies_dir": "/my/custom/morphologies/dir"
                                }
                            }
                        }
                    ],
                "edges": []
                }
            }
        cc = CircuitConfig(json.dumps(contents), PATH)
        pp = cc.node_population_properties('nodes-A')
        assert pp.morphologies_dir == "/my/custom/morphologies/dir"

        contents = {
            "manifest": {
                "$BASE_DIR": "./",
                },
            "networks": {
                "nodes": [
                    {
                        "nodes_file": "$BASE_DIR/nodes1.h5",
                        "populations": {
                            "nodes-A": {
                                "type": "biophysical",
                                "biophysical_neuron_models_dir": "/some/dir",
                                "alternate_morphologies": {
                                    "h5v1": "/my/custom/morphologies/dir",
                                    "neurolucida-asc": "/my/custom/morphologies/dir"
                                    }
                                }
                            }
                        }
                    ],
                "edges": []
                }
            }
        cc = CircuitConfig(json.dumps(contents), PATH)
        pp = cc.node_population_properties('nodes-A')
        assert pp.morphologies_dir == ""
        assert pp.alternate_morphology_formats == {
            'neurolucida-asc': '/my/custom/morphologies/dir',
            'h5v1': '/my/custom/morphologies/dir',
            }

        contents = {
              "manifest": {
                "$NETWORK_DIR": "./data",
                "$COMPONENT_DIR": "./"
              },
              "components": {
                "morphologies_dir": "$COMPONENT_DIR/morphologies",
                "biophysical_neuron_models_dir": "$COMPONENT_DIR/biophysical_neuron_models",
                "alternate_morphologies": {
                  "h5v1": "$COMPONENT_DIR/morphologies/h5"
                }
              },
              "networks": {
                "edges": [
                  {
                    "edges_file": "$NETWORK_DIR/edges1.h5",
                    "populations": {
                      "edges-AB": {
                        "morphologies_dir": "/my/custom/morphologies/dir"
                      }
                    }
                  }
                ],
                "nodes":[]
              }
            }
        cc = CircuitConfig(json.dumps(contents), PATH)
        ep = cc.edge_population_properties('edges-AB')
        assert ep.morphologies_dir == "/my/custom/morphologies/dir"


class TestSimulationConfig(unittest.TestCase):
    def setUp(self):
        self.config = SimulationConfig.from_file(
                        os.path.join(PATH, 'config', 'simulation_config.json'))

    def test_basic(self):
        self.assertEqual(self.config.base_path, os.path.abspath(os.path.join(PATH, 'config')))

        self.assertEqual(self.config.run.tstop, 1000)
        self.assertEqual(self.config.run.dt, 0.025)
        self.assertEqual(self.config.run.random_seed, 201506)
        self.assertEqual(self.config.run.spike_threshold, -35.5)
        self.assertEqual(self.config.run.integration_method,
                         SimulationConfig.Run.IntegrationMethod.crank_nicolson_ion)
        self.assertEqual(self.config.run.stimulus_seed, 111)
        self.assertEqual(self.config.run.ionchannel_seed, 222)
        self.assertEqual(self.config.run.minis_seed, 333)
        self.assertEqual(self.config.run.synapse_seed, 444)
        self.assertEqual(self.config.report('lfp').electrodes_file,
                         os.path.abspath(os.path.join(PATH, 'config/electrodes/electrode_weights.h5')))

        self.assertEqual(self.config.output.output_dir,
                         os.path.abspath(os.path.join(PATH, 'config/some/path/output')))
        self.assertEqual(self.config.output.spikes_file,
                         os.path.abspath(os.path.join(PATH, 'config/some/path/output/out.h5')))
        self.assertEqual(self.config.output.log_file, '')
        self.assertEqual(self.config.output.spikes_sort_order,
                         SimulationConfig.Output.SpikesSortOrder.by_id)

        self.assertEqual(self.config.conditions.celsius, 35.0)
        self.assertEqual(self.config.conditions.v_init, -80)
        self.assertEqual(self.config.conditions.spike_location,
                         SimulationConfig.Conditions.SpikeLocation.AIS)
        self.assertEqual(self.config.conditions.extracellular_calcium, None)
        self.assertEqual(self.config.conditions.randomize_gaba_rise_time, False)
        self.assertEqual(self.config.conditions.mechanisms, {'ProbAMPANMDA_EMS': {'property2': -1,
                                                                                  'property1': False},
                                                             'GluSynapse': {'property4': 'test',
                                                                            'property3': 0.025}})
        modifications = {o.name: o for o in self.config.conditions.modifications()}
        self.assertEqual(modifications["applyTTX"].type.name, "ttx")
        self.assertEqual(modifications["applyTTX"].node_set, "single")
        self.assertEqual(modifications["no_SK_E2"].type.name, "configure_all_sections")
        self.assertEqual(modifications["no_SK_E2"].node_set, "single")
        self.assertEqual(modifications["no_SK_E2"].section_configure, "%s.gSK_E2bar_SK_E2 = 0")
        self.assertEqual(modifications["apical_block_NaTg"].type.name, "section_list")
        self.assertEqual(modifications["apical_block_NaTg"].node_set, "single")
        self.assertEqual(modifications["apical_block_NaTg"].section_configure, "apical.gbar_NaTg = 0")
        self.assertEqual(modifications["apical[10]_KTst_NaTg_block"].type.name, "section")
        self.assertEqual(modifications["apical[10]_KTst_NaTg_block"].node_set, "single")
        self.assertEqual(modifications["apical[10]_KTst_NaTg_block"].section_configure, "apic[10].gbar_KTst = 0; apic[10].gbar_NaTg = 0")
        self.assertEqual(modifications["Ca_hotspot_dend[10]_manipulation"].type.name, "compartment_set")
        self.assertEqual(modifications["Ca_hotspot_dend[10]_manipulation"].compartment_set, "dend_ca_hotspot_name")
        self.assertEqual(modifications["Ca_hotspot_dend[10]_manipulation"].section_configure, "gbar_Ca_HVA2 = 1.5; gbar_Ca_LVA = 2")


        self.assertEqual(self.config.list_report_names,
                         { "axonal_comp_centers", "cell_imembrane", "compartment", "soma", "lfp", "compartment_set_v" })

        Report = SimulationConfig.Report
        self.assertEqual(self.config.report('soma').cells, 'Column')
        self.assertEqual(self.config.report('soma').type, Report.Type.compartment)
        self.assertEqual(self.config.report('soma').compartments, Report.Compartments.center)
        self.assertEqual(self.config.report('soma').enabled, True)
        self.assertEqual(self.config.report('soma').file_name,
                         os.path.abspath(os.path.join(self.config.output.output_dir, 'soma.h5')))
        self.assertEqual(self.config.report('compartment').dt, 0.1)
        self.assertEqual(self.config.report('compartment').sections, Report.Sections.all)
        self.assertEqual(self.config.report('compartment').compartments, Report.Compartments.all)
        self.assertEqual(self.config.report('compartment').enabled, False)
        self.assertEqual(self.config.report('axonal_comp_centers').start_time, 0)
        self.assertEqual(self.config.report('axonal_comp_centers').compartments, Report.Compartments.center)
        self.assertEqual(self.config.report('axonal_comp_centers').scaling, Report.Scaling.none)
        self.assertEqual(self.config.report('axonal_comp_centers').file_name,
                         os.path.abspath(os.path.join(self.config.output.output_dir, 'axon_centers.h5')))
        self.assertEqual(self.config.report('cell_imembrane').end_time, 500)
        self.assertEqual(self.config.report('cell_imembrane').type.name, 'summation')
        self.assertEqual(self.config.report('cell_imembrane').variable_name, 'i_membrane, IClamp')
        self.assertEqual(self.config.report('lfp').type, Report.Type.lfp)
        self.assertEqual(self.config.report('compartment_set_v').type, Report.Type.compartment_set)
        self.assertEqual(self.config.report('compartment_set_v').sections, Report.Sections.invalid)
        self.assertEqual(self.config.report('compartment_set_v').compartments, Report.Compartments.invalid)
        self.assertEqual(self.config.report('compartment_set_v').compartment_set, "cs0")

        self.assertEqual(self.config.network,
                         os.path.abspath(os.path.join(PATH, 'config/circuit_config.json')))
        self.assertEqual(self.config.target_simulator.name, 'CORENEURON')
        circuit_conf = CircuitConfig.from_file(self.config.network)
        self.assertEqual(self.config.node_sets_file, circuit_conf.node_sets_path)
        self.assertEqual(self.config.compartment_sets_file, os.path.abspath(os.path.join(PATH, 'config/compartment_sets.json')))
        self.assertEqual(self.config.node_set, 'Column')

        self.assertEqual(self.config.list_input_names,
                         ["ex_linear",
                          "ex_linear_compartment_set",
                          "ex_rel_linear",
                          "ex_pulse",
                          "ex_sinusoidal",
                          "ex_sinusoidal_default_dt",
                          "ex_subthreshold",
                          "ex_shotnoise",
                          "ex_hyperpolarizing",
                          "ex_seclamp",
                          "ex_noise_meanpercent",
                          "ex_noise_mean",
                          "ex_rel_shotnoise",
                          "ex_abs_shotnoise",
                          "ex_replay",
                          "ex_input_replay",
                          "ex_OU",
                          "ex_rel_OU",
                          "ex_efields",
                          "ex_efields_noramp",
                          "ex_poisson",
                          ])

        self.assertEqual(self.config.input('ex_linear').input_type.name, 'current_clamp')
        self.assertEqual(self.config.input('ex_linear').module.name, 'linear')
        self.assertEqual(self.config.input('ex_linear').delay, 0)
        self.assertEqual(self.config.input('ex_linear').duration, 15)
        self.assertEqual(self.config.input('ex_linear').node_set, "Column")
        self.assertEqual(self.config.input('ex_linear').compartment_set, None)
        self.assertEqual(self.config.input('ex_linear').amp_start, 0.15)
        self.assertEqual(self.config.input('ex_linear').amp_end, 0.15)

        self.assertEqual(self.config.input('ex_linear_compartment_set').node_set, None)
        self.assertEqual(self.config.input('ex_linear_compartment_set').compartment_set, "cs1")

        self.assertEqual(self.config.input('ex_rel_linear').input_type.name, 'current_clamp')
        self.assertEqual(self.config.input('ex_rel_linear').module.name, 'relative_linear')
        self.assertEqual(self.config.input('ex_rel_linear').delay, 0)
        self.assertEqual(self.config.input('ex_rel_linear').duration, 1000)
        self.assertEqual(self.config.input('ex_rel_linear').node_set, "Column")
        self.assertEqual(self.config.input('ex_rel_linear').percent_start, 80)
        self.assertEqual(self.config.input('ex_rel_linear').percent_end, 20)

        self.assertEqual(self.config.input('ex_pulse').input_type.name, 'current_clamp')
        self.assertEqual(self.config.input('ex_pulse').module.name, 'pulse')
        self.assertEqual(self.config.input('ex_pulse').delay, 10)
        self.assertEqual(self.config.input('ex_pulse').duration, 80)
        self.assertEqual(self.config.input('ex_pulse').node_set, "Mosaic")
        self.assertEqual(self.config.input('ex_pulse').width, 1)
        self.assertEqual(self.config.input('ex_pulse').frequency, 80)

        self.assertEqual(self.config.input('ex_sinusoidal').input_type.name, 'current_clamp')
        self.assertEqual(self.config.input('ex_sinusoidal').module.name, 'sinusoidal')
        self.assertEqual(self.config.input('ex_sinusoidal').delay, 10)
        self.assertEqual(self.config.input('ex_sinusoidal').duration, 80)
        self.assertEqual(self.config.input('ex_sinusoidal').node_set, "Mosaic")
        self.assertEqual(self.config.input('ex_sinusoidal').frequency, 8)
        self.assertEqual(self.config.input('ex_sinusoidal').amp_start, 0.2)
        self.assertEqual(self.config.input('ex_sinusoidal').dt, 0.5)

        self.assertEqual(self.config.input('ex_sinusoidal_default_dt').input_type.name, 'current_clamp')
        self.assertEqual(self.config.input('ex_sinusoidal_default_dt').module.name, 'sinusoidal')
        self.assertEqual(self.config.input('ex_sinusoidal_default_dt').delay, 10)
        self.assertEqual(self.config.input('ex_sinusoidal_default_dt').duration, 80)
        self.assertEqual(self.config.input('ex_sinusoidal_default_dt').node_set, "Mosaic")
        self.assertEqual(self.config.input('ex_sinusoidal_default_dt').frequency, 80)
        self.assertEqual(self.config.input('ex_sinusoidal_default_dt').amp_start, 2)
        self.assertEqual(self.config.input('ex_sinusoidal_default_dt').dt, 0.025)

        self.assertEqual(self.config.input('ex_noise_meanpercent').input_type.name, 'current_clamp')
        self.assertEqual(self.config.input('ex_noise_meanpercent').module.name, 'noise')
        self.assertEqual(self.config.input('ex_noise_meanpercent').delay, 0)
        self.assertEqual(self.config.input('ex_noise_meanpercent').duration, 5000)
        self.assertEqual(self.config.input('ex_noise_meanpercent').node_set, "Rt_RC")

        self.assertEqual(self.config.input('ex_subthreshold').percent_less, 80)
        self.assertEqual(self.config.input('ex_shotnoise').rise_time, 0.4)
        self.assertEqual(self.config.input('ex_shotnoise').amp_mean, 70)
        self.assertEqual(self.config.input('ex_shotnoise').reversal, 10)
        self.assertEqual(self.config.input('ex_shotnoise').random_seed, None)

        self.assertEqual(self.config.input('ex_hyperpolarizing').duration, 1000)

        self.assertEqual(self.config.input('ex_noise_meanpercent').mean_percent, 0.01)
        self.assertEqual(self.config.input('ex_noise_meanpercent').mean, None)

        self.assertEqual(self.config.input('ex_noise_mean').input_type.name, 'current_clamp')
        self.assertEqual(self.config.input('ex_noise_mean').module.name, 'noise')
        self.assertEqual(self.config.input('ex_noise_mean').delay, 0)
        self.assertEqual(self.config.input('ex_noise_mean').duration, 5000)
        self.assertEqual(self.config.input('ex_noise_mean').node_set, "Rt_RC")
        self.assertEqual(self.config.input('ex_noise_mean').mean, 0)
        self.assertEqual(self.config.input('ex_noise_mean').mean_percent, None)

        self.assertEqual(self.config.input('ex_rel_shotnoise').input_type.name, 'current_clamp')
        self.assertEqual(self.config.input('ex_rel_shotnoise').module.name, 'relative_shot_noise')
        self.assertEqual(self.config.input('ex_rel_shotnoise').delay, 0)
        self.assertEqual(self.config.input('ex_rel_shotnoise').duration, 1000)
        self.assertEqual(self.config.input('ex_rel_shotnoise').node_set, "L5E")
        self.assertEqual(self.config.input('ex_rel_shotnoise').random_seed, 230522)
        self.assertEqual(self.config.input('ex_rel_shotnoise').dt, 0.25)
        self.assertEqual(self.config.input('ex_rel_shotnoise').reversal, 0)
        self.assertEqual(self.config.input('ex_rel_shotnoise').relative_skew, 0.5)

        self.assertEqual(self.config.input('ex_replay').input_type.name, 'spikes')
        self.assertEqual(self.config.input('ex_replay').module.name, 'synapse_replay')
        self.assertEqual(self.config.input('ex_replay').delay, 0)
        self.assertEqual(self.config.input('ex_replay').duration, 40000)
        self.assertEqual(self.config.input('ex_replay').node_set, "Column")
        self.assertEqual(self.config.input('ex_replay').spike_file,
                         os.path.abspath(os.path.join(PATH, 'config/replay.h5')))

        self.assertEqual(self.config.input('ex_input_replay').input_type.name, 'current_clamp')
        self.assertEqual(self.config.input('ex_input_replay').module.name, 'replay')
        self.assertEqual(self.config.input('ex_input_replay').delay, 5)
        self.assertEqual(self.config.input('ex_input_replay').duration, 250)
        self.assertEqual(self.config.input('ex_input_replay').node_set, "Column")
        self.assertEqual(self.config.input('ex_input_replay').path,
                         os.path.abspath(os.path.join(PATH, 'config/current_replay.h5')))

        self.assertEqual(self.config.input('ex_abs_shotnoise').input_type.name, "conductance")
        self.assertEqual(self.config.input('ex_abs_shotnoise').mean, 50)
        self.assertEqual(self.config.input('ex_abs_shotnoise').sigma, 5)
        self.assertEqual(self.config.input('ex_abs_shotnoise').reversal, 10)
        self.assertEqual(self.config.input('ex_abs_shotnoise').random_seed, None)
        self.assertEqual(self.config.input('ex_abs_shotnoise').represents_physical_electrode, True)
        self.assertEqual(self.config.input('ex_abs_shotnoise').relative_skew, 0.1)

        self.assertEqual(self.config.input('ex_OU').module.name, "ornstein_uhlenbeck")
        self.assertEqual(self.config.input('ex_OU').input_type.name, "conductance")
        self.assertEqual(self.config.input('ex_OU').tau, 2.8)
        self.assertEqual(self.config.input('ex_OU').reversal, 10)
        self.assertEqual(self.config.input('ex_OU').mean, 50)
        self.assertEqual(self.config.input('ex_OU').sigma, 5)
        self.assertEqual(self.config.input('ex_OU').random_seed, None)
        self.assertEqual(self.config.input('ex_OU').represents_physical_electrode, False)

        self.assertEqual(self.config.input('ex_rel_OU').input_type.name, "current_clamp")
        self.assertEqual(self.config.input('ex_rel_OU').tau, 2.8)
        self.assertEqual(self.config.input('ex_rel_OU').reversal, 0)
        self.assertEqual(self.config.input('ex_rel_OU').mean_percent, 70)
        self.assertEqual(self.config.input('ex_rel_OU').sd_percent, 10)
        self.assertEqual(self.config.input('ex_rel_OU').random_seed, 230522)

        self.assertEqual(self.config.input('ex_seclamp').voltage, 1.1)
        self.assertEqual(self.config.input('ex_seclamp').series_resistance, 0.5)
        self.assertEqual(self.config.input('ex_seclamp').duration_levels, [0, 10, 20, 30])
        self.assertEqual(self.config.input('ex_seclamp').voltage_levels, [1.5, 2, 3, 4])

        self.assertEqual(self.config.input('ex_efields').input_type.name, "extracellular_stimulation")
        self.assertEqual(self.config.input('ex_efields').module.name, "spatially_uniform_e_field")
        self.assertEqual(self.config.input('ex_efields').delay, 0)
        self.assertEqual(self.config.input('ex_efields').duration, 1000)
        self.assertEqual(self.config.input('ex_efields').node_set, "Mosaic")
        self.assertEqual(self.config.input('ex_efields').ramp_up_time, 100)
        self.assertEqual(self.config.input('ex_efields').ramp_down_time, 10)
        fields = self.config.input('ex_efields').fields
        self.assertEqual(len(fields), 4)
        self.assertEqual(fields[0].Ex, 0.1)
        self.assertEqual(fields[0].Ey, 0.2)
        self.assertEqual(fields[0].Ez, 0.3)
        self.assertEqual(fields[0].frequency, 10.)
        self.assertEqual(fields[0].phase, 0.5)
        self.assertEqual(fields[1].Ex, 0.4)
        self.assertEqual(fields[1].Ey, 0.5)
        self.assertEqual(fields[1].Ez, 0.6)
        self.assertEqual(fields[1].frequency, 0.)
        self.assertEqual(fields[1].phase, 0.)
        self.assertEqual(fields[2].Ex, 0.7)
        self.assertEqual(fields[2].Ey, 0.8)
        self.assertEqual(fields[2].Ez, 0.9)
        self.assertEqual(fields[2].frequency, 100.)
        self.assertEqual(fields[2].phase, 0.)
        self.assertEqual(fields[3].frequency, 0.)
        self.assertEqual(fields[3].phase, -0.1)

        self.assertEqual(self.config.input('ex_efields_noramp').input_type.name, "extracellular_stimulation")
        self.assertEqual(self.config.input('ex_efields_noramp').module.name, "spatially_uniform_e_field")
        self.assertEqual(self.config.input('ex_efields_noramp').delay, 0)
        self.assertEqual(self.config.input('ex_efields_noramp').duration, 1000)
        self.assertEqual(self.config.input('ex_efields_noramp').node_set, "Mosaic")
        self.assertEqual(self.config.input('ex_efields_noramp').ramp_up_time, 0.)
        self.assertEqual(self.config.input('ex_efields_noramp').ramp_down_time, 0.)
        fields = self.config.input('ex_efields_noramp').fields
        self.assertEqual(len(fields), 1)
        self.assertEqual(fields[0].Ex, 0.1)
        self.assertEqual(fields[0].Ey, 0.2)
        self.assertEqual(fields[0].Ez, 0.3)
        self.assertEqual(fields[0].frequency, 0.)
        self.assertEqual(fields[0].phase, 0.)

        self.assertEqual(self.config.input('ex_poisson').input_type.name, "spikes")
        self.assertEqual(self.config.input('ex_poisson').module.name, "poisson")
        self.assertEqual(self.config.input('ex_poisson').delay, 1)
        self.assertEqual(self.config.input('ex_poisson').duration, 555)
        self.assertEqual(self.config.input('ex_poisson').node_set, "All")
        self.assertEqual(self.config.input('ex_poisson').rate, 4.9)
        self.assertEqual(self.config.input('ex_poisson').weight, 3.5)

        overrides = {o.name: o for o in self.config.connection_overrides()}
        self.assertEqual(overrides['ConL3Exc-Uni'].source, 'Excitatory')
        self.assertEqual(overrides['ConL3Exc-Uni'].target, 'Mosaic')
        self.assertEqual(overrides['ConL3Exc-Uni'].weight, 1)
        self.assertEqual(overrides['ConL3Exc-Uni'].spont_minis, 0.01)
        self.assertEqual(overrides['ConL3Exc-Uni'].modoverride, 'GluSynapse')
        self.assertEqual(overrides['ConL3Exc-Uni'].delay, 0.5)
        self.assertEqual(overrides['ConL3Exc-Uni'].synapse_delay_override, None)
        self.assertEqual(overrides['ConL3Exc-Uni'].synapse_configure, None)
        self.assertEqual(overrides['ConL3Exc-Uni'].neuromodulation_dtc, None)
        self.assertEqual(overrides['ConL3Exc-Uni'].neuromodulation_strength, None)
        self.assertIsNone(overrides['GABAB_erev'].weight)
        self.assertEqual(overrides['GABAB_erev'].spont_minis, None)
        self.assertEqual(overrides['GABAB_erev'].synapse_delay_override, 0.5)
        self.assertEqual(overrides['GABAB_erev'].delay, 0)
        self.assertEqual(overrides['GABAB_erev'].modoverride, None)
        self.assertEqual(overrides['GABAB_erev'].synapse_configure, '%s.e_GABAA = -82.0 tau_d_GABAB_ProbGABAAB_EMS = 77')
        self.assertEqual(overrides['GABAB_erev'].neuromodulation_dtc, 100)
        self.assertEqual(overrides['GABAB_erev'].neuromodulation_strength, 0.75)

        self.assertEqual(self.config.metadata,
                         {'sim_version': 1, 'note': 'first attempt of simulation', 'v_float': 0.5, 'v_bool': False})
        self.assertEqual(self.config.beta_features, {'v_str': 'abcd', 'v_int': 10, 'v_float': 0.5, 'v_bool': False})

    def test_expanded_json(self):
        config = json.loads(self.config.expanded_json)
        self.assertEqual(config['output']['output_dir'], 'some/path/output')

    def test_empty_connection_overrides(self):
        contents = {
          "manifest": {
            "$CIRCUIT_DIR": "./circuit"
          },
          "network": "$CIRCUIT_DIR/circuit_config.json",
          "run": { "random_seed": 12345, "dt": 0.05, "tstop": 1000 },
          "connection_overrides": []
        }
        conf = SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(conf.connection_overrides(), [])

    def test_connection_override_null_weight(self):
        contents = {
          "run": { "random_seed": 12345, "dt": 0.05, "tstop": 1000 },
          "connection_overrides": [
            { "name": "null_weight", "source": "A", "target": "B", "weight": None }
          ]
        }
        conf = SimulationConfig(json.dumps(contents), "./")
        self.assertIsNone(conf.connection_overrides()[0].weight)

    def test_empty_conditions(self):
        contents = {
          "manifest": { "$CIRCUIT_DIR": "./circuit" },
          "network": "$CIRCUIT_DIR/circuit_config.json",
          "run": { "random_seed": 12345, "dt": 0.05, "tstop": 1000 },
          "connection_overrides": []
        }
        conf = SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(conf.conditions.celsius, 34.0)
        self.assertEqual(conf.conditions.v_init, -80)

    def test_run(self):
        contents = {
          "manifest": {
            "$CIRCUIT_DIR": "./circuit"
          },
          "network": "$CIRCUIT_DIR/circuit_config.json",
          "run": {
            "random_seed": 12345,
            "dt": 0.05,
            "tstop": 1000
          }
        }
        conf = SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(conf.run.stimulus_seed, 0)
        self.assertEqual(conf.run.ionchannel_seed, 0)
        self.assertEqual(conf.run.minis_seed, 0)
        self.assertEqual(conf.run.synapse_seed, 0)
        self.assertEqual(conf.run.spike_threshold, -30.0)

    def test_seclamp_without_duration_levels(self):
        contents = {
          "manifest": {
            "$CIRCUIT_DIR": "./circuit"
          },
          "network": "$CIRCUIT_DIR/circuit_config.json",
          "run": { "random_seed": 12345, "dt": 0.05, "tstop": 1000 },
          "inputs": {
            "seclamp": {
                "input_type": "voltage_clamp",
                "module": "seclamp",
                "delay": 0,
                "duration": 1000,
                "node_set": "L5E",
                "voltage": 1.1,
                "series_resistance": 0.5
            }
          }
        }
        conf = SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(conf.input("seclamp").duration_levels, [])
        self.assertEqual(conf.input("seclamp").voltage_levels, [])

    def test_simulation_config_failures(self):
        contents = {
          "manifest": {
            "$CIRCUIT_DIR": "./circuit"
          },
          "network": "$CIRCUIT_DIR/circuit_config.json",
          "run": { "random_seed": 12345, "dt": 0.05, "tstop": 1000 },
          "connection_overrides": {"foo": "bar"}
        }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(e.exception.args, ('`connection_overrides` must be an array', ))

        contents = {
          "run": { "random_seed": 12345, "dt": 0.05, "tstop": 1000 },
          "inputs" : {
            "ex_replay": {
                "input_type": "spikes",
                "module": "synapse_replay",
                "delay": 0.0,
                "duration": 40000.0,
                "spike_file": "replay.dat",
                "node_set": "Column"
            }
          }
        }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(e.exception.args, ('Replay spike_file should be a SONATA h5 file', ))

        contents = {
            "run": { "random_seed": 12345, "dt": 0.05, "tstop": 1000 },
            "inputs" : {
                "ex_linear": {
                    "input_type": "current_clamp",
                    "module": "linear",
                    "amp_start": 0.15,
                    "delay": 0,
                    "duration": 15,
                    "node_set":"Column",
                    "compartment_set":"cs1"
                }
            }
        }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(e.exception.args, ('`node_set` is not allowed if `compartment_set` is set in input ex_linear', ))

        contents = {
            "run": { "random_seed": 12345, "dt": 0.05, "tstop": 1000 },
            "inputs" : {
                "ex_linear": {
                    "input_type": "current_clamp",
                    "module": "linear",
                    "amp_start": 0.15,
                    "delay": 0,
                    "duration": 15
                }
            }
        }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(e.exception.args, ('One of `node_set` or `compartment_set` need to have a value in input ex_linear', ))

        # test negative duration in any input
        contents = {
            "run": { "random_seed": 12345, "dt": 0.05, "tstop": 1000 },
            "inputs" : {
                "ex_linear": {
                    "input_type": "current_clamp",
                    "module": "linear",
                    "amp_start": 0.15,
                    "delay": 0,
                    "node_set": "ABC",
                    "duration": -0.0001
                }
            }
        }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(e.exception.args, ('`duration` must be non-negative in input ex_linear', ))

    def test_uniform_efields_input_failures(self):
        # wrong module for extracellular stimulation input
        contents = {
          "run": {
            "random_seed": 12345,
            "dt": 0.05,
            "tstop": 1000
          },
          "inputs": {
            "ex_replay": {
              "input_type": "extracellular_stimulation",
              "module": "synapse_replay",
              "delay": 0.0,
              "duration": 40000.0,
              "spike_file": "replay.h5",
              "node_set": "Column"
            }
          }
        }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(e.exception.args, ("An `input` has module `synapse_replay` and input_type `extracellular_stimulation` which mismatch", ))

        # wrong input_type for replay input
        contents = {
          "run": {
            "random_seed": 12345,
            "dt": 0.05,
            "tstop": 1000
          },
          "inputs": {
            "ex_input_replay": {
              "input_type": "conductance",
              "module": "replay",
              "delay": 5.0,
              "duration": 250.0,
              "path": "current_replay.h5",
              "interpolate": True,
              "node_set": "Column"
            }
          }
        }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(e.exception.args, ("An `input` has module `replay` and input_type `conductance` which mismatch", ))

        # missing fields in spatially_uniform_e_field
        contents = {
            "run": {
                "random_seed": 12345,
                "dt": 0.05,
                "tstop": 1000
            },
            "inputs": {
                "ex_efields": {
                "input_type": "extracellular_stimulation",
                "module": "spatially_uniform_e_field",
                "delay": 0.0,
                "duration": 40000.0,
                "node_set": "Column",
                "ramp_up_time": 10.0
                }
            }
            }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(e.exception.args, ("Could not find 'fields' in 'input ex_efields'", ))

        # fields must be an array in spatially_uniform_e_field
        contents = {
          "run": {
            "random_seed": 12345,
            "dt": 0.05,
            "tstop": 1000
          },
          "inputs": {
            "ex_efields": {
              "input_type": "extracellular_stimulation",
              "module": "spatially_uniform_e_field",
              "delay": 0.0,
              "duration": 40000.0,
              "node_set": "Column",
              "ramp_up_time": 10.0,
              "fields": {"a":1, "b":2}
            }
          }
        }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(e.exception.args, ("'fields' must be an array in 'input ex_efields'", ))

        # fields should not be empty in spatially_uniform_e_field
        contents = {
          "run": {
            "random_seed": 12345,
            "dt": 0.05,
            "tstop": 1000
          },
          "inputs": {
            "ex_efields": {
              "input_type": "extracellular_stimulation",
              "module": "spatially_uniform_e_field",
              "delay": 0.0,
              "duration": 40000.0,
              "node_set": "Column",
              "ramp_up_time": 10.0,
              "fields": []
            }
          }
        }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(e.exception.args, ("'fields' is empty in 'input ex_efields'", ))

        # Missing mandatory parameters in fields
        contents = {
          "run": {
            "random_seed": 12345,
            "dt": 0.05,
            "tstop": 1000
          },
          "inputs": {
            "ex_efields": {
              "input_type": "extracellular_stimulation",
              "module": "spatially_uniform_e_field",
              "delay": 0.0,
              "duration": 40000.0,
              "node_set": "Column",
              "ramp_up_time": 10.0,
              "fields": [
                {
                  "Ex": 0.1,
                  "frequency": 1.0
                }
              ]
            }
          }
        }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(e.exception.args, ("Could not find 'Ey' in 'input ex_efields fields'", ))

        # Must be non-negative frequency in fields
        contents = {
          "run": {
            "random_seed": 12345,
            "dt": 0.05,
            "tstop": 1000
          },
          "inputs": {
            "ex_efields": {
              "input_type": "extracellular_stimulation",
              "module": "spatially_uniform_e_field",
              "delay": 0.0,
              "duration": 40000.0,
              "node_set": "Column",
              "ramp_up_time": 10.0,
              "fields": [
                {
                  "Ex": 0.1,
                  "Ey": 0.2,
                  "Ez": 0.3,
                  "frequency": -1.0
                }
              ]
            }
          }
        }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(e.exception.args, ("'frequency' must be non-negative in 'input ex_efields fields'", ))

        # Frequency should be < 1000/(2*dt) (dt in ms) in fields
        contents = {
          "run": {
            "random_seed": 12345,
            "dt": 0.05,
            "tstop": 1000
          },
          "inputs": {
            "ex_efields": {
              "input_type": "extracellular_stimulation",
              "module": "spatially_uniform_e_field",
              "delay": 0.0,
              "duration": 40000.0,
              "node_set": "Column",
              "ramp_up_time": 10.0,
              "fields": [
                {
                  "Ex": 0.1,
                  "Ey": 0.2,
                  "Ez": 0.3,
                  "frequency": 1.0
                },
                {
                  "Ex": 0.1,
                  "Ey": 0.2,
                  "Ez": 0.3,
                  "frequency": 20000
                }
              ]
            }
          }
        }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(e.exception.args, (
                "'frequency 20000' must be less than the Nyquist frequency of the simulation 1/(2*dt) = 10000 in 'input ex_efields fields'",
                ))

    def test_target_simulator_types(self):
        contents: dict = {
            "run": {
                "random_seed": 12345,
                "dt": 0.05,
                "tstop": 1000
                }
            }

        # default to NEURON, since no `network` exists to check
        res = SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(res.target_simulator, SimulationConfig.SimulatorType.UNSPECIFIED)

        contents["target_simulator"] = "NEURON"
        res = SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(res.target_simulator, SimulationConfig.SimulatorType.NEURON)

        contents["target_simulator"] = "CORENEURON"
        res = SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(res.target_simulator, SimulationConfig.SimulatorType.CORENEURON)

        contents["target_simulator"] = "LearningEngine"
        res = SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(res.target_simulator, SimulationConfig.SimulatorType.LearningEngine)

        contents["target_simulator"] = "NEST"
        res = SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(res.target_simulator, SimulationConfig.SimulatorType.NEST)

        contents["target_simulator"] = "fake-simulator"
        with self.assertRaises(SonataError):
            self.assertRaises(SimulationConfig(json.dumps(contents), "./"))

        # when it doesn't exist in the simulation_config, fallback to circuit_config
        contents["network"] = "config/circuit_config.json"
        del contents["target_simulator"]
        res = SimulationConfig(json.dumps(contents), PATH)
        self.assertEqual(res.target_simulator, SimulationConfig.SimulatorType.CORENEURON)

    def test_seclamp_failures(self):
        # SEClamp with delay
        contents = {
            "run": {
                "random_seed": 12345,
                "dt": 0.05,
                "tstop": 1000
            },
            "inputs": {
                "seclamp": {
                    "input_type": "voltage_clamp",
                    "node_set": "Column",
                    "module": "seclamp",
                    "delay": 0.01,
                    "duration": 100.0,
                    "voltage": 10
                }
            }
        }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(e.exception.args, (
                "`delay` is not applicable to SEClamp, must be zero in input seclamp",
                ))

        # SEClamp with different length of voltage_levels and duration_levels
        contents = {
            "run": {
                "random_seed": 12345,
                "dt": 0.05,
                "tstop": 1000
            },
          "inputs": {
                "seclamp": {
                    "input_type": "voltage_clamp",
                    "node_set": "Column",
                    "module": "seclamp",
                    "delay": 0.0,
                    "duration": 100.0,
                    "voltage": 10,
                    "duration_levels": [10.0, 20.0],
                    "voltage_levels": [10.0, 20.0, 30.0]
                }
            }
        }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(e.exception.args, ("`duration_levels` and `voltage_levels` must have the same size in input seclamp", ))

        # SEClamp with duration_levels that contains negative values
        contents = {
          "run": {
            "random_seed": 12345,
            "dt": 0.05,
            "tstop": 1000
          },
          "inputs" : {
            "seclamp": {
                "input_type": "voltage_clamp",
                "node_set": "Column",
                "module": "seclamp",
                "delay": 0.0,
                "duration": 100.0,
                "voltage": 10,
                "duration_levels": [-0.00000005, 10.0, 20.0],
                "voltage_levels": [10.0, 20.0, 30.0]
            }
          }
        }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(e.exception.args, ("`duration_levels` must contain only non-negative values in input seclamp",))

        # SEClamp with duration_levels that exceed the total duration
        contents = {
            "run": {
                "random_seed": 12345,
                "dt": 0.05,
                "tstop": 1000
            },
            "inputs" : {
                "seclamp": {
                    "input_type": "voltage_clamp",
                    "node_set": "Column",
                    "module": "seclamp",
                    "delay": 0.0,
                    "duration": 10.0,
                    "voltage": 10,
                    "duration_levels": [5.000001, 3.0, 2.0],
                    "voltage_levels": [10.0, 20.0, 30.0]
                }
            }
        }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), "./")
        self.assertEqual(e.exception.args, ("Sum of `duration_levels` must not exceed the total `duration` in input seclamp",))

    def test_duplicate_key_name_rejection(self):
        # duplicate report section key
        contents = """
            {
                "reports": {
                        "test_dup": {
                        "cells": "dummy",
                        "sections": "soma",
                        "type": "compartment",
                        "variable_name": "v",
                        "dt": 0.05,
                        "start_time": 0,
                        "end_time": 500
                    },
                    "test_dup": {
                        "cells": "dummy",
                        "sections": "all",
                        "type": "compartment",
                        "variable_name": "v",
                        "dt": 0.05,
                        "start_time": 0,
                        "end_time": 500
                    }
                }
            }
            """
        with self.assertRaises(SonataError) as e:
            SimulationConfig(contents, "./")
        self.assertEqual(e.exception.args, ("Duplicate key 'test_dup' in 'reports'",))

        # duplicate input section key
        contents = """
        {
          "inputs": {
              "spikeReplay_dup": {
                  "module": "synapse_replay",
                  "input_type": "spikes",
                  "spike_file": "input.h5",
                  "delay": 0,
                  "duration": 1000,
                  "node_set": "nodesPopA"
              },
              "spikeReplay_dup": {
                  "module": "synapse_replay",
                  "input_type": "spikes",
                  "spike_file": "input.h5",
                  "delay": 0,
                  "duration": 1000,
                  "node_set": "nodesPopA"
                }
            }
        }
        """
        with self.assertRaises(SonataError) as e:
            SimulationConfig(contents, "./")
        self.assertEqual(e.exception.args,("Duplicate key 'spikeReplay_dup' in 'inputs'",))

        #duplicate connection_override name
        contents = """
        {
          "run": {
            "dt": 0.05,
            "tstop": 1000,
            "random_seed": 0
          },
          "connection_overrides": [
            {
                "name": "dup_conn",
                "source": "A",
                "target": "B",
                "synapse_configure": "%s.dummy=1"
            },
            {
                "name": "dup_conn",
                "source": "A",
                "target": "B",
                "synapse_configure": "%s.dummy=1"
            }
          ]
        }
        """
        with self.assertRaises(SonataError) as e:
            SimulationConfig(contents, "./")
        self.assertEqual(e.exception.args,("Duplicate name 'dup_conn' in 'connection_overrides'",))

        #duplicate condition modification name
        contents = """
        {
          "run": {
            "dt": 0.05,
            "tstop": 1000,
            "random_seed": 0
          },
          "conditions": {
            "modifications": [
              {
                "name": "TTXdup",
                "node_set": "single",
                "type": "ttx"
              },
              {
                "name": "TTXdup",
                "node_set": "single",
                "type": "ttx"
              }
            ]
          }
        }
        """
        with self.assertRaises(SonataError) as e:
            SimulationConfig(contents, "./")
        self.assertEqual(e.exception.args,("Duplicate name 'TTXdup' in 'modifications'",))

    def test_lfp_report_without_variable_name(self):
        """LFP report without variable_name should parse without error."""
        contents = {
            "run": {"tstop": 100, "dt": 0.025, "random_seed": 1},
            "reports": {
                "my_lfp": {
                    "type": "lfp",
                    "unit": "mV",
                    "dt": 0.1,
                    "start_time": 0,
                    "end_time": 100,
                    "electrodes_file": "electrodes/electrode_weights.h5"
                }
            }
        }
        config = SimulationConfig(json.dumps(contents), './')
        self.assertEqual(config.report('my_lfp').type, SimulationConfig.Report.Type.lfp)
        self.assertEqual(config.report('my_lfp').variable_name, '')

    def test_lfp_report_rejects_variable_name(self):
        """LFP report with variable_name should raise an error."""
        contents = {
            "run": {"tstop": 100, "dt": 0.025, "random_seed": 1},
            "reports": {
                "my_lfp": {
                    "type": "lfp",
                    "variable_name": "v",
                    "unit": "mV",
                    "dt": 0.1,
                    "start_time": 0,
                    "end_time": 100,
                    "electrodes_file": "electrodes/electrode_weights.h5"
                }
            }
        }
        with self.assertRaises(SonataError) as e:
            SimulationConfig(json.dumps(contents), './')
        self.assertIn("variable_name", str(e.exception))

    def test_lfp_report_requires_electrodes_file(self):
        """LFP report without electrodes_file should raise an error."""
        contents = {
            "run": {"tstop": 100, "dt": 0.025, "random_seed": 1},
            "reports": {
                "my_lfp": {
                    "type": "lfp",
                    "unit": "mV",
                    "dt": 0.1,
                    "start_time": 0,
                    "end_time": 100
                }
            }
        }
        with self.assertRaises(SonataError) as ctx:
            SimulationConfig(json.dumps(contents), './')
        self.assertIn("electrodes_file", str(ctx.exception))

    def test_lfp_report_rejects_empty_electrodes_file(self):
        """LFP report with empty electrodes_file should raise an error."""
        contents = {
            "run": {"tstop": 100, "dt": 0.025, "random_seed": 1},
            "reports": {
                "my_lfp": {
                    "type": "lfp",
                    "unit": "mV",
                    "dt": 0.1,
                    "start_time": 0,
                    "end_time": 100,
                    "electrodes_file": ""
                }
            }
        }
        self.assertRaises(SonataError, SimulationConfig, json.dumps(contents), './')

    def test_lfp_report_method(self):
        """An LFP report's method defaults to by_cell, and can be sum."""
        contents = {
            "run": {"tstop": 100, "dt": 0.025, "random_seed": 1},
            "reports": {
                "per_cell": {
                    "type": "lfp",
                    "dt": 0.1,
                    "start_time": 0,
                    "end_time": 100,
                    "electrodes_file": "electrodes/electrode_weights.h5"
                },
                "summed": {
                    "type": "lfp",
                    "method": "sum",
                    "dt": 0.1,
                    "start_time": 0,
                    "end_time": 100,
                    "electrodes_file": "electrodes/electrode_weights.h5"
                }
            }
        }
        config = SimulationConfig(json.dumps(contents), './')
        self.assertEqual(config.report('per_cell').method, SimulationConfig.Report.Method.by_cell)
        self.assertEqual(config.report('summed').method, SimulationConfig.Report.Method.sum)

    def test_lfp_report_rejects_invalid_method(self):
        """An LFP report's method must be by_cell or sum."""
        contents = {
            "run": {"tstop": 100, "dt": 0.025, "random_seed": 1},
            "reports": {
                "my_lfp": {
                    "type": "lfp",
                    "method": "mean",
                    "dt": 0.1,
                    "start_time": 0,
                    "end_time": 100,
                    "electrodes_file": "electrodes/electrode_weights.h5"
                }
            }
        }
        with self.assertRaises(SonataError) as ctx:
            SimulationConfig(json.dumps(contents), './')
        self.assertIn("method", str(ctx.exception))

    def test_non_lfp_report_rejects_method(self):
        """method on a non-LFP report should raise an error."""
        contents = {
            "run": {"tstop": 100, "dt": 0.025, "random_seed": 1},
            "reports": {
                "my_report": {
                    "type": "compartment",
                    "variable_name": "v",
                    "method": "sum",
                    "dt": 0.1,
                    "start_time": 0,
                    "end_time": 100
                }
            }
        }
        with self.assertRaises(SonataError) as ctx:
            SimulationConfig(json.dumps(contents), './')
        self.assertIn("method", str(ctx.exception))

    def test_run_rejects_electrodes_file(self):
        """electrodes_file in run section should raise an error."""
        contents = {
            "run": {"tstop": 100, "dt": 0.025, "random_seed": 1,
                    "electrodes_file": "some_file.h5"},
            "reports": {}
        }
        self.assertRaises(SonataError, SimulationConfig, json.dumps(contents), './')

    def test_non_lfp_report_rejects_electrodes_file(self):
        """electrodes_file on non-LFP report should raise an error."""
        contents = {
            "run": {"tstop": 100, "dt": 0.025, "random_seed": 1},
            "reports": {
                "my_report": {
                    "type": "compartment",
                    "variable_name": "v",
                    "unit": "mV",
                    "dt": 0.1,
                    "start_time": 0,
                    "end_time": 100,
                    "electrodes_file": "some_file.h5"
                }
            }
        }
        self.assertRaises(SonataError, SimulationConfig, json.dumps(contents), './')

    def test_report_rejects_empty_variable_name(self):
        """Non-LFP report with empty variable_name should raise an error."""
        contents = {
            "run": {"tstop": 100, "dt": 0.025, "random_seed": 1},
            "reports": {
                "my_report": {
                    "type": "compartment",
                    "variable_name": "",
                    "unit": "mV",
                    "dt": 0.1,
                    "start_time": 0,
                    "end_time": 100
                }
            }
        }
        self.assertRaises(SonataError, SimulationConfig, json.dumps(contents), './')

    def test_output_absolute_paths(self):
        contents = {
            "run": {"tstop": 100, "dt": 0.025, "random_seed": 1},
        }
        sc = SimulationConfig(json.dumps(contents), '/some/path/')
        self.assertEqual(sc.output.output_dir, "/some/path/output")
        self.assertEqual(sc.output.log_file, "")
        self.assertEqual(sc.output.spikes_file, "/some/path/output/out.h5")

        contents = {
            "run": {"tstop": 100, "dt": 0.025, "random_seed": 1},
            "output": {}
        }
        sc = SimulationConfig(json.dumps(contents), '/some/path/')
        self.assertEqual(sc.output.output_dir, "/some/path/output")
        self.assertEqual(sc.output.log_file, "")
        self.assertEqual(sc.output.spikes_file, "/some/path/output/out.h5")

        contents = {
            "run": {"tstop": 100, "dt": 0.025, "random_seed": 1},
            "output": {"log_file": "log_file"}
        }
        sc = SimulationConfig(json.dumps(contents), '/some/path/')
        self.assertEqual(sc.output.output_dir, "/some/path/output")
        self.assertEqual(sc.output.log_file, "/some/path/output/log_file")
        self.assertEqual(sc.output.spikes_file, "/some/path/output/out.h5")
