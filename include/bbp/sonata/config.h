/*************************************************************************
 * Copyright (C) 2018-2021 Blue Brain Project
 *                         Jonas Karlsson <jonas.karlsson@epfl.ch>
 *                         Juan Hernando <juan.hernando@epfl.ch>
 *
 * This file is part of 'libsonata', distributed under the terms
 * of the GNU Lesser General Public License version 3.
 *
 * See top-level COPYING.LESSER and COPYING files for details.
 *************************************************************************/

#pragma once

#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include <bbp/sonata/edges.h>
#include <bbp/sonata/nodes.h>
#include <optional>

#include "common.h"

#include <variant>


namespace bbp {
namespace sonata {

using variantValueType = std::variant<bool, std::string, int, double>;

enum class SimulatorType {
    invalid = -1,
    NEURON,
    CORENEURON,
    LEARNINGENGINE,
    BRIAN2,
    NEST,
    UNSPECIFIED
};

struct CommonPopulationProperties {
    /**
     * Population type
     */
    std::string type;

    /**
     * Path to underlying elements H5 file.
     * It is discouraged to directly access the contents of the file.
     * Instead use 'libsonata' to read this file.
     */
    std::string elementsPath;

    /**
     * Path to underlying types csv file.
     * It is discouraged to directly access the contents of the file.
     * Instead use 'libsonata' to read this file.
     */
    std::string typesPath;

    /**
     * Path to the template HOC files defining the E-Mode
     */
    std::string biophysicalNeuronModelsDir;

    /**
     * Path to the templates for point neurons
     */
    std::string pointNeuronModelsDir;

    /**
     * Path to the mechanisms required for the circuit
     */
    std::string mechanismsDir;

    /**
     * Path to the model files of the population, e.g. the synapse helper HOC files that the
     * edges of a chemical population name in 'model_template'
     */
    std::string modelsDir;

    /**
     * Path to the directory containing the morphologies
     */
    std::string morphologiesDir;

    /**
     * Dictionary for alternate directory paths.
     */
    std::unordered_map<std::string, std::string> alternateMorphologyFormats;
};

/**
 * Node population-specific network information.
 */
struct SONATA_API NodePopulationProperties: public CommonPopulationProperties {
    /**
     * Path to spatial_segment_index
     */
    std::string spatialSegmentIndexDir;

    /**
     * Path to the .h5 file containing the vasculature morphology. Only for vasculature node
     * populations where it is mandatory.
     */
    std::optional<std::string> vasculatureFile{std::nullopt};

    /**
     *Path to the .obj file containing the mesh of a vasculature morphology. Only for vasculature
     *node populations where it is mandatory.
     */
    std::optional<std::string> vasculatureMesh{std::nullopt};

    /**
     * Path to the .h5 storing microdomain data. Only for astrocyte node populations where it is
     * mandatory.
     */
    std::optional<std::string> microdomainsFile{std::nullopt};
};

/**
 * Edge population-specific network information.
 */
struct SONATA_API EdgePopulationProperties: public CommonPopulationProperties {
    /**
     * Path to spatial_synapse_index
     */
    std::string spatialSynapseIndexDir;

    /**
     * Path to spatial_segment_index
     */
    std::optional<std::string> endfeetMeshesFile{std::nullopt};

    /**
     * Path to the directory containing the dendritic spine morphologies.
     */
    std::optional<std::string> spineMorphologiesDir{std::nullopt};
};

/**
 *  Read access to a SONATA circuit config file.
 */
class SONATA_API CircuitConfig
{
  public:
    enum class ConfigStatus {
        /// needed for parsing json contents that are null / not an enum value
        invalid,
        /// all mandatory properties exist, and the config should return
        /// correct values in all possible cases
        complete,
        /**
         * Partial configs relax the requirements:
             - can be missing the top level networks key
             - can be missing the nodes and edges properties under network
             - mandatory properties aren't enforced (for example for biophysical circuits)
         */
        partial
    };

    /**
     * Parses a SONATA JSON config file.
     *
     * \throws SonataError on:
     *          - Ill-formed JSON
     *          - Missing mandatory entries (in any depth)
     *          - Missing entries which become mandatory when another entry is present
     *          - Multiple populations with the same name in different edge/node networks
     */
    CircuitConfig(const std::string& contents, const std::string& basePath);

    /**
     * Loads a SONATA JSON config file from disk and returns a CircuitConfig object which
     * parses it.
     *
     * \throws SonataError on:
     *          - Non accesible file (does not exists / does not have read access)
     *          - Ill-formed JSON
     *          - Missing mandatory entries (in any depth)
     *          - Missing entries which become mandatory when another entry is present
     *          - Multiple populations with the same name in different edge/node networks
     */
    static CircuitConfig fromFile(const std::string& path);

    /**
     * Returns the `completeness` of the checks that are performed for the
     * circuit; see `ConfigStatus` for more information
     */
    ConfigStatus getCircuitConfigStatus() const;

    /**
     * Returns the path to the node sets file.
     */
    const std::string& getNodeSetsPath() const;

    /**
     * Returns the path to the compartment sets file.
     */
    const std::string& getCompartmentSetsPath() const;

    /**
     * Returns target simulator
     */
    const SimulatorType& getTargetSimulator() const;

    /**
     *  Returns a set with all available population names across all the node networks.
     */
    std::set<std::string> listNodePopulations() const;

    /**
     * Creates and returns a NodePopulation object, initialized from the given population,
     * and the node network it belongs to.
     *
     * \throws SonataError if the given population does not exist in any node network.
     */
    NodePopulation getNodePopulation(const std::string& name, const Hdf5Reader& hdf5_reader) const;
    NodePopulation getNodePopulation(const std::string& name) const;
    /**
     * Returns a set with all available population names across all the edge networks.
     */
    std::set<std::string> listEdgePopulations() const;

    /**
     * Creates and returns an EdgePopulation object, initialized from the given population,
     * and the edge network it belongs to.
     *
     * \throws SonataError if the given population does not exist in any edge network.
     */
    EdgePopulation getEdgePopulation(const std::string& name, const Hdf5Reader& hdf5_reader) const;
    EdgePopulation getEdgePopulation(const std::string& name) const;

    /**
     * Return a structure containing node population specific properties, falling
     * back to network properties if there are no population-specific ones.
     *
     * \throws SonataError if the given population name does not correspond to any existing
     *         node population.
     */
    NodePopulationProperties getNodePopulationProperties(const std::string& name) const;

    /**
     * Return a structure containing edge population specific properties, falling
     * back to network properties if there are no population-specific ones.
     *
     * \throws SonataError if the given population name does not correspond to any existing
     *         edge population.
     */
    EdgePopulationProperties getEdgePopulationProperties(const std::string& name) const;

    /**
     * Returns the configuration file JSON whose variables have been expanded by the
     * manifest entries.
     */
    const std::string& getExpandedJSON() const;

  private:
    struct Components {
        std::string morphologiesDir;
        std::unordered_map<std::string, std::string> alternateMorphologiesDir;
        std::string biophysicalNeuronModelsDir;
        std::string pointNeuronModelsDir;
        std::string mechanismsDir;
        std::string modelsDir;

        std::optional<std::string> vasculatureFile{std::nullopt};
        std::optional<std::string> vasculatureMesh{std::nullopt};
        std::optional<std::string> endfeetMeshesFile{std::nullopt};
        std::optional<std::string> microdomainsFile{std::nullopt};
        std::optional<std::string> spineMorphologiesDir{std::nullopt};
    };

    class Parser;

    // Circuit config json string whose paths and variables have been expanded to include
    // manifest variables
    std::string _expandedJSON;

    // How strict we are checking the circuit config
    ConfigStatus _status = ConfigStatus::complete;

    // Path to the nodesets file
    std::string _nodeSetsFile;

    // Node populations that override default components variables
    std::unordered_map<std::string, NodePopulationProperties> _nodePopulationProperties;

    // Edge populations that override default components variables
    std::unordered_map<std::string, EdgePopulationProperties> _edgePopulationProperties;

    // Name of simulator
    SimulatorType _targetSimulator;
};

/**
 *  Read access to a SONATA simulation config file.
 */
class SONATA_API SimulationConfig
{
  public:
    /**
     * Parameters defining global simulation settings for spike reports
     */
    struct Run {
        enum class IntegrationMethod { invalid = -1, euler, crank_nicolson, crank_nicolson_ion };

        static constexpr double DEFAULT_spikeThreshold = -30.0;
        static constexpr IntegrationMethod DEFAULT_IntegrationMethod = IntegrationMethod::euler;
        static constexpr int DEFAULT_stimulusSeed = 0;
        static constexpr int DEFAULT_ionchannelSeed = 0;
        static constexpr int DEFAULT_minisSeed = 0;
        static constexpr int DEFAULT_synapseSeed = 0;

        /// Biological simulation end time in milliseconds
        double tstop{};
        /// Integration step duration in milliseconds
        double dt{};
        /// Random seed
        int randomSeed{};
        /// The spike detection threshold. Default is -30mV
        double spikeThreshold = DEFAULT_spikeThreshold;
        /// Selects the NEURON/CoreNEURON integration method. This parameter sets the NEURON
        /// global variable h.secondorder, default is "euler".
        IntegrationMethod integrationMethod = DEFAULT_IntegrationMethod;
        /// A non-negative integer used for seeding noise stimuli and any other future stochastic
        /// stimuli, default is 0.
        int stimulusSeed = DEFAULT_stimulusSeed;
        /// A non-negative integer used for seeding stochastic ion channels, default is 0.
        int ionchannelSeed = DEFAULT_ionchannelSeed;
        /// A non-negative integer used for seeding the Poisson processes that drives the minis,
        /// default is 0.
        int minisSeed = DEFAULT_minisSeed;
        /// A non-negative integer used for seeding stochastic synapses, default is 0.
        int synapseSeed = DEFAULT_synapseSeed;
    };
    /**
     * Parameters to override simulator output for spike reports
     */
    struct Output {
        enum class SpikesSortOrder { invalid = -1, none, by_id, by_time };

        static constexpr char DEFAULT_outputDir[] = "output";
        static constexpr char DEFAULT_logFile[] = "";
        static constexpr char DEFAULT_spikesFile[] = "out.h5";
        static constexpr SpikesSortOrder DEFAULT_sortOrder = SpikesSortOrder::by_time;

        /// Spike report file output directory. Default is "output"
        std::string outputDir = DEFAULT_outputDir;
        /// Filename where console output is written. Default is STDOUT.
        std::string logFile = DEFAULT_logFile;
        /// Spike report file name. Default is "out.h5"
        std::string spikesFile = DEFAULT_spikesFile;
        /// The sorting order of the spike report. Default is "by_time"
        SpikesSortOrder sortOrder = DEFAULT_sortOrder;
    };
    /**
     * Base class for condition modifications
     */
    struct ModificationBase {
        enum class ModificationType {
            invalid = -1,
            TTX,
            ConfigureAllSections,
            SectionList,
            Section,
            CompartmentSet
        };

        /// Name of the manipulation. Supported values are “TTX”, “ConfigureAllSections”,
        /// "SectionList", "Section" and "CompartmentSet".
        ModificationType type;
        /// Name of the modification setting.
        std::string name;
    };
    /**
     * Base class for condition modifications applied to node sets
     */
    struct ModificationNodeSetBase: public ModificationBase {
        /// Node set which receives the manipulation
        std::string nodeSet;
    };

    /**
     * Base class for condition modifications applied to compartment sets
     */
    struct ModificationCompartmentSetBase: public ModificationBase {
        /// Compartment set which receives the manipulation
        std::string compartmentSet;
    };
    /**
     * ttx modification class
     */
    struct ModificationTTX: public ModificationNodeSetBase {
    };
    /**
     * configure_all_sections modification class
     */
    struct ModificationConfigureAllSections: public ModificationNodeSetBase {
        /// For "configure_all_sections" manipulation, a snippet of python code to perform one or
        /// more assignments involving section attributes, for all sections that have all the
        /// referenced attributes. The format is "%s.xxxx; %s.xxxx; ...".
        std::string sectionConfigure;
    };
    /**
     * section_list modification class
     */
    struct ModificationSectionList: public ModificationNodeSetBase {
        /// For "section_list" manipulation, a snippet of python code to perform one or
        /// more assignments involving attributes on the sections. Entries should be of the form,
        /// e.g. "apical.gbar_NaTg = 0.0; apical.cm = 1".
        std::string sectionConfigure;
    };
    /**
     * section modification class
     */
    struct ModificationSection: public ModificationNodeSetBase {
        /// For "section" manipulation, a snippet of python code to perform one or more
        /// assignments involving attributes on the section. Entries should be of the form, e.g.
        /// "apic[10].gbar_KTst = 0; apic[10].gbar_NaTg = 0".
        std::string sectionConfigure;
    };
    /**
     * compartment_set modification class
     */
    struct ModificationCompartmentSet: public ModificationCompartmentSetBase {
        /// For "compartment_set" manipulation, a snippet of python code to perform one or
        /// more assignments involving attributes on the compartment set. Entries should be of the
        /// form, e.g. "gbar_KTst = 0; gbar_NaTg = 0".
        std::string sectionConfigure;
    };

    using Modification = std::variant<ModificationTTX,
                                      ModificationConfigureAllSections,
                                      ModificationSectionList,
                                      ModificationSection,
                                      ModificationCompartmentSet>;

    /**
     * Parameters defining global experimental conditions.
     */
    struct Conditions {
        enum class SpikeLocation { invalid = -1, soma, AIS };
        static constexpr double DEFAULT_celsius = 34.0;
        static constexpr double DEFAULT_vInit = -80.0;
        static constexpr SpikeLocation DEFAULT_spikeLocation = SpikeLocation::soma;
        static constexpr bool DEFAULT_randomizeGabaRiseTime = false;

        /// Temperature of experiment. Default is 34.0
        double celsius = DEFAULT_celsius;
        /// Initial membrane voltage in mV. Default is -80
        double vInit = DEFAULT_vInit;
        /// The spike detection location. Can be either ‘soma’ or 'AIS'. Default is 'soma'
        SpikeLocation spikeLocation = DEFAULT_spikeLocation;
        /// Extracellular calcium concentration, being applied to the synapse uHill parameter in
        /// order to scale the U parameter of synapses. Default is None.
        std::optional<double> extracellularCalcium{std::nullopt};
        /// Enable legacy behavior to randomize the GABA_A rise time in the helper functions.
        /// Default is false
        bool randomizeGabaRiseTime = DEFAULT_randomizeGabaRiseTime;
        /// Properties to assign values to variables in synapse MOD files.
        /// The format is a dictionary with keys being the SUFFIX names and values being
        /// dictionaries of variables' names and values.
        std::unordered_map<std::string, std::unordered_map<std::string, variantValueType>>
            mechanisms;
        /// List of modifications that mimics experimental manipulations to the circuit.
        std::vector<Modification> modifications;
        /// Method to return the full list of modifications in the Conditions section.
        const std::vector<Modification>& getModifications() const noexcept;
    };
    /**
     * List of report parameters collected during the simulation
     */
    struct Report {
        enum class Sections { invalid = -1, soma, axon, dend, apic, all };
        enum class Type { invalid = -1, compartment, lfp, summation, synapse, compartment_set };
        enum class Scaling { invalid = -1, none, area };
        enum class Compartments { invalid = -1, center, all };
        enum class Method { invalid = -1, by_cell, sum };


        /// Node sets on which to report
        std::string cells;
        /// Sections on which to report. Default value: "soma"
        Sections sections;
        /// Report type.
        Type type;
        /// For summation type, specify the handling of density values.
        /// Default value: "area"
        Scaling scaling;
        /// For compartment type, select compartments to report.
        /// Default value: "center"(for sections: soma), "all"(for other sections)
        Compartments compartments;
        /// Name of the compartment set (from compartment_set.json) used for generating the report.
        std::string compartment_set;
        /// The simulation variable to access. The variables available are model dependent. For
        /// summation type, it supports multiple variables by comma separated strings. E.g. “ina”,
        /// "AdEx.V_M, v", "i_membrane, IClamp".
        std::string variableName;
        /// Descriptive text of the unit recorded. Not validated for correctness
        std::string unit;
        /// Interval between reporting steps in milliseconds
        double dt{};
        /// Time to step reporting in milliseconds
        double startTime{};
        /// Time to stop reporting in milliseconds
        double endTime{};
        /// Report filename. Default is "<report name>.h5"
        std::string fileName;
        /// Allows for suppressing a report so that is not created. Default is true
        bool enabled = true;
        /// Filename that contains the weights for the LFP calculation (LFP reports only).
        std::string electrodesFile;
        /// For LFP reports, whether to write each cell's contribution to each electrode
        /// ("by_cell") or, for each population, the sum over its cells ("sum").
        /// Default value: "by_cell"
        Method method;
    };

    using ReportMap = std::unordered_map<std::string, Report>;

    struct InputBase {
        enum class Module {
            invalid = -1,
            linear,
            relative_linear,
            pulse,
            sinusoidal,
            subthreshold,
            hyperpolarizing,
            synapse_replay,
            seclamp,
            noise,
            shot_noise,
            relative_shot_noise,
            absolute_shot_noise,
            ornstein_uhlenbeck,
            relative_ornstein_uhlenbeck,
            spatially_uniform_e_field,
            poisson,
            replay
        };

        enum class InputType {
            invalid = -1,
            spikes,
            extracellular_stimulation,
            current_clamp,
            voltage_clamp,
            conductance
        };

        /// Type of stimulus
        Module module{Module::invalid};
        /// Type of input
        InputType inputType{InputType::invalid};
        /// Time when input is activated (ms)
        double delay{};
        /// Time duration for how long input is activated (ms)
        double duration{};
        /// Node set which is affected by input. Not allowed in case of CompartmentSet
        std::optional<std::string> nodeSet{std::nullopt};
        /// CompartmentSet which is affected by the input. It has priority over nodeSet
        std::optional<std::string> compartmentSet{std::nullopt};
    };

    struct InputLinear: public InputBase {
        /// The amount of current initially injected (nA)
        double ampStart{};
        /// The final current when a stimulus concludes (nA)
        double ampEnd{};
        /// Whether this input represents a physical electrode. Default is false
        bool representsPhysicalElectrode = false;
    };

    struct InputRelativeLinear: public InputBase {
        /// The percentage of a cell's threshold current to inject
        double percentStart{};
        /// The percentage of a cell's threshold current to inject at the end
        double percentEnd{};
        /// Whether this input represents a physical electrode. Default is false
        bool representsPhysicalElectrode = false;
    };

    struct InputPulse: public InputBase {
        /// The amount of current initially injected (nA)
        double ampStart{};
        /// The length of time each pulse lasts (ms)
        double width{};
        /// The frequency of pulse trains (Hz)
        double frequency{};
        /// Whether this input represents a physical electrode. Default is false
        bool representsPhysicalElectrode = false;
    };

    struct InputSinusoidal: public InputBase {
        /// The peak amplitude of the sinusoid. Given in nA.
        double ampStart{};
        /// The frequency of the sinusoidal waveform. Given in Hz.
        double frequency{};
        /// Timestep of generated signal in ms. Default is 0.025 ms
        double dt{};
        /// Whether this input represents a physical electrode. Default is false
        bool representsPhysicalElectrode = false;
    };

    struct InputSubthreshold: public InputBase {
        /// A percentage adjusted from 100 of a cell's threshold current
        double percentLess{};
        /// Whether this input represents a physical electrode. Default is false
        bool representsPhysicalElectrode = false;
    };

    struct InputHyperpolarizing: public InputBase {
        /// Whether this input represents a physical electrode. Default is false
        bool representsPhysicalElectrode = false;
    };

    struct InputSynapseReplay: public InputBase {
        /// The location of the file with the spike info for injection, file extension must be .h5
        std::string spikeFile;
    };

    struct InputSeclamp: public InputBase {
        /// The initial membrane voltage in mV at which the targeted cells should be held at time =
        /// 0
        double voltage{};
        /// The series resistance (Mohm), default is 0.01 Mohm
        double seriesResistance{};
        /// The durations of each step stimulus
        std::vector<double> durationLevels;
        /// The membrane voltages the targeted cells should be held at in mV for each step
        std::vector<double> voltageLevels;
    };

    struct InputNoise: public InputBase {
        /// The mean value of current to inject (nA), default = None
        std::optional<double> mean{std::nullopt};
        /// The mean value of current to inject as a percentage of threshold current, default = None
        std::optional<double> meanPercent{std::nullopt};
        /// State var to track whether the value of injected noise current is mean or
        /// mean_percent
        double variance{};
        /// Whether this input represents a physical electrode. Default is false
        bool representsPhysicalElectrode = false;
    };

    struct InputShotNoise: public InputBase {
        /// The rise time of the bi-exponential shots (ms)
        double riseTime{};
        /// The decay time of the bi-exponential shots (ms)
        double decayTime{};
        /// Override the random seed to introduce correlations between cells, default = None
        std::optional<int> randomSeed{std::nullopt};
        /// Reversal potential for conductance injection in mV. Default is 0
        double reversal{};
        /// Timestep of generated signal in ms. Default is 0.25 ms
        double dt{};
        /// Rate of Poisson events (Hz)
        int rate{};
        /// The mean of gamma-distributed amplitudes in nA (current_clamp) or uS (conductance)
        double ampMean{};
        /// The variance of gamma-distributed amplitudes in nA^2 (current_clamp) or uS^2
        /// (conductance)
        double ampVar{};
        /// Whether this input represents a physical electrode. Default is false
        bool representsPhysicalElectrode = false;
    };

    struct InputRelativeShotNoise: public InputBase {
        /// The rise time of the bi-exponential shots (ms)
        double riseTime{};
        /// The decay time of the bi-exponential shots (ms)
        double decayTime{};
        /// Override the random seed to introduce correlations between cells, default = None
        std::optional<int> randomSeed{std::nullopt};
        /// Reversal potential for conductance injection in mV. Default is 0
        double reversal{};
        /// Timestep of generated signal in ms. Default is 0.25 ms
        double dt{};
        /// Signal mean as percentage of a cell’s threshold current (current_clamp) or inverse input
        /// resistance (conductance)
        double meanPercent{};
        /// signal std dev as percentage of a cell’s threshold current (current_clamp) or inverse
        /// input resistance (conductance).
        double sdPercent{};
        /// Whether this input represents a physical electrode. Default is false
        bool representsPhysicalElectrode = false;
        /// Signal skewness as a fraction in [0, 1] representing a value between the minimum and
        /// maximum skewness values compatible with the given signal mean and std dev. Default is
        /// 0.5.
        double relativeSkew{};
    };

    struct InputAbsoluteShotNoise: public InputBase {
        /// The rise time of the bi-exponential shots (ms)
        double riseTime{};
        /// The decay time of the bi-exponential shots (ms)
        double decayTime{};
        /// Override the random seed to introduce correlations between cells, default = None
        std::optional<int> randomSeed{std::nullopt};
        /// Reversal potential for conductance injection in mV. Default is 0
        double reversal{};
        /// Timestep of generated signal in ms. Default is 0.25 ms
        double dt{};
        /// Signal mean in nA (current_clamp) or uS (conductance).
        double mean{};
        /// signal std dev in nA (current_clamp) or uS (conductance).
        double sigma{};
        /// Whether this input represents a physical electrode. Default is false
        bool representsPhysicalElectrode = false;
        /// Signal skewness as a fraction in [0, 1] representing a value between the minimum and
        /// maximum skewness values compatible with the given signal mean and std dev. Default is
        /// 0.5.
        double relativeSkew{};
    };

    struct InputOrnsteinUhlenbeck: public InputBase {
        /// Relaxation time constant in ms
        double tau{};
        /// Reversal potential for conductance injection in mV. Default is 0
        double reversal{};
        /// Timestep of generated signal in ms. Default is 0.25 ms
        double dt{};
        /// Override the random seed to introduce correlations between cells, default = None
        std::optional<int> randomSeed{std::nullopt};
        /// Signal mean in nA (current_clamp) or uS (conductance)
        double mean{};
        /// Signal std dev in nA (current_clamp) or uS (conductance)
        double sigma{};
        /// Whether this input represents a physical electrode. Default is false
        bool representsPhysicalElectrode = false;
    };

    struct InputRelativeOrnsteinUhlenbeck: public InputBase {
        /// Relaxation time constant in ms
        double tau{};
        /// Reversal potential for conductance injection in mV. Default is 0
        double reversal{};
        /// Timestep of generated signal in ms. Default is 0.25 ms
        double dt{};
        /// Override the random seed to introduce correlations between cells, default = None
        std::optional<int> randomSeed{std::nullopt};
        /// Signal mean as percentage of a cell’s threshold current (current_clamp) or inverse input
        /// resistance (conductance)
        double meanPercent{};
        /// Signal std dev as percentage of a cell’s threshold current (current_clamp) or inverse
        /// input resistance (conductance)
        double sdPercent{};
        /// Whether this input represents a physical electrode. Default is false
        bool representsPhysicalElectrode = false;
    };

    /// @brief Data structure for an electric field
    struct EField {
        /// Peak amplitude of the cosinusoid in the x-direction, in V/m
        double ex{};
        /// Peak amplitude of the cosinusoid in the y-direction, in V/m
        double ey{};
        /// Peak amplitude of the cosinusoid in the z-direction, in V/m
        double ez{};
        /// Frequency of the cosinusoid, in Hz. Must be non-negative. Default is 0.
        /// The signal will be generated with the same time step as the simulation, so frequency
        /// should be less than the Nyquist frequency of the simulation (i.e., 1000/(2*dt), dt in
        /// ms).
        double frequency{};
        /// Phase of the cosinusoid, in radians. Default is 0.
        double phase{};
    };

    /// @brief Data structure for spatially_uniform_e_field input. The potential field is defined as
    /// the sum of an arbitrary number of potential fields which vary cosinusoidally in time, and
    /// whose gradient (i.e., E field) is constant.
    struct InputSpatiallyUniformEField: public InputBase {
        /// A list of EFields which are summed to produce the total stimulus.
        std::vector<EField> fields;
        /// Duration during which the signal amplitude ramps up linearly from 0, in ms. Default is 0
        /// ms.
        double rampUpTime;
        /// Duration during which the signal amplitude ramps down linearly to 0, in ms. Default is 0
        /// ms.
        double rampDownTime;
    };

    /// Poisson Spike input; modelled after Brian2::PoissonInput
    struct InputPoissonSpike: public InputBase {
        /// Rate of the inputs
        double rate{};

        /// Weight per synapse
        double weight{};
    };

    struct InputReplay: public InputBase {
        /// Path to the input file to replay.
        std::string path;

        /// Whether the signal should be interpolated.
        bool interpolate;
    };

    using Input = std::variant<std::monostate,
                               InputLinear,
                               InputRelativeLinear,
                               InputPulse,
                               InputSinusoidal,
                               InputSubthreshold,
                               InputHyperpolarizing,
                               InputSynapseReplay,
                               InputSeclamp,
                               InputNoise,
                               InputShotNoise,
                               InputRelativeShotNoise,
                               InputAbsoluteShotNoise,
                               InputOrnsteinUhlenbeck,
                               InputRelativeOrnsteinUhlenbeck,
                               InputSpatiallyUniformEField,
                               InputPoissonSpike,
                               InputReplay>;

    using InputMap = std::unordered_map<std::string, Input>;

    /**
     * List of connection parameters to adjust the synaptic strength or other properties of edges
     *  between two sets of nodes
     */
    struct ConnectionOverride {
        /// the name of the connection override
        std::string name;
        /// node_set specifying presynaptic nodes
        std::string source;
        /// node_set specifying postsynaptic nodes
        std::string target;
        /// Scalar to adjust synaptic strength. Unset (None) means this override leaves the weight
        /// as set by earlier overrides (1 if none sets it).
        std::optional<double> weight{std::nullopt};
        /// Rate to spontaneously trigger the synapses in this connection_override, default = None
        std::optional<double> spontMinis{std::nullopt};
        /// Snippet of hoc code to be executed on the synapses in this connection_override, default
        /// = None
        std::optional<std::string> synapseConfigure{std::nullopt};
        /// Synapse helper files to instantiate the synapses in this connection_override, default =
        /// None
        std::optional<std::string> modoverride{std::nullopt};
        /// Value to override the synaptic delay time originally set in the edge file (ms),
        /// default = None.
        std::optional<double> synapseDelayOverride{std::nullopt};
        /// Adjustments from weight of this connection_override are applied after the specified
        /// delay has elapsed in ms, default = 0.
        double delay{0.};
        /// To override the neuromod_dtc values between the selected source and target neurons for
        /// the neuromodulatory projection. Given in ms.
        std::optional<double> neuromodulationDtc{std::nullopt};
        /// To override the neuromod_strength values between the selected source and target neurons
        /// for the neuromodulatory projection. Given in muM.
        std::optional<double> neuromodulationStrength{std::nullopt};
    };

    /**
     * Parses a SONATA JSON simulation configuration file.
     *
     * \throws SonataError on:
     *          - Ill-formed JSON
     *          - Missing mandatory entries (in any depth)
     */
    SimulationConfig(const std::string& content, const std::string& basePath);

    /**
     * Loads a SONATA JSON simulation config file from disk and returns a SimulationConfig object
     * which parses it.
     *
     * \throws SonataError on:
     *          - Non accesible file (does not exists / does not have read access)
     *          - Ill-formed JSON
     *          - Missing mandatory entries (in any depth)
     */
    static SimulationConfig fromFile(const std::string& path);

    /**
     * Returns the base path of the simulation config file
     */
    const std::string& getBasePath() const noexcept;

    /**
     * Returns the JSON content of the simulation config file
     */
    const std::string& getJSON() const noexcept;

    /**
     * Returns circuit config file associated with this simulation config
     */
    const std::string& getNetwork() const noexcept;

    /**
     * Returns the Run section of the simulation configuration.
     */
    const Run& getRun() const noexcept;

    /**
     * Returns the Output section of the simulation configuration.
     */
    const Output& getOutput() const noexcept;

    /**
     * Returns the Conditions section of the simulation configuration.
     */
    const Conditions& getConditions() const noexcept;

    /**
     * Returns the names of the reports
     */
    std::set<std::string> listReportNames() const;

    /**
     * Returns the given report parameters.
     *
     * \throws SonataError if the given report name does not correspond with any existing
     *         report.
     */
    const Report& getReport(const std::string& name) const;

    /**
     * Returns the names of the inputs in the order they appear in the config
     */
    const std::vector<std::string>& listInputNames() const noexcept;

    /**
     * Returns the given input parameters.
     *
     * \throws SonataError if the given input name does not exist
     */
    const Input& getInput(const std::string& name) const;

    /**
     * Returns the full list of connection overrides
     *
     */
    const std::vector<ConnectionOverride>& getConnectionOverrides() const noexcept;

    /**
     * Returns the name of simulator, default = NEURON
     * \throws SonataError if the given value is neither NEURON nor CORENEURON
     */
    const SimulatorType& getTargetSimulator() const;

    /**
     * Returns the path of node sets file overriding node_sets_file provided in _network,
     * default is empty in case of no setting in _network
     */
    const std::string& getNodeSetsFile() const noexcept;

    /**
     * Returns the path of compartment sets file
     */
    const std::string& getCompartmentSetsFile() const noexcept;

    /**
     * Returns the name of the node set to be instantiated for the simulation, default = None
     */
    const std::optional<std::string>& getNodeSet() const noexcept;

    /**
     * Returns the name of the compartment set to be instantiated for the simulation, default = None
     */
    const std::optional<std::string>& getCompartmentSet() const noexcept;

    /**
     * Returns the metadata section
     */
    const std::unordered_map<std::string, variantValueType>& getMetaData() const noexcept;


    /**
     * Returns the beta_features section
     */
    const std::unordered_map<std::string, variantValueType>& getBetaFeatures() const noexcept;

    /**
     * Returns the configuration file JSON whose variables have been expanded by the
     * manifest entries.
     */
    const std::string& getExpandedJSON() const;

  private:
    // JSON string
    std::string _expandedJSON;
    // Base path of the simulation config file
    std::string _basePath;

    // Run section
    Run _run;
    // Output section
    Output _output;
    // List of reports
    ReportMap _reports;
    // Conditions section
    Conditions _conditions;
    // Path of circuit config file for the simulation
    std::string _network;
    // List of inputs
    InputMap _inputs;
    // Input names in config-file order
    std::vector<std::string> _inputNames;
    // List of connections
    std::vector<ConnectionOverride> _connection_overrides;
    // Name of simulator
    SimulatorType _targetSimulator;
    // Path of node sets file
    std::string _nodeSetsFile;
    // Path of compartment sets file
    std::string _compartmentSetsFile;
    // Name of node set
    std::optional<std::string> _nodeSet{std::nullopt};
    // Remarks on the simulation
    std::unordered_map<std::string, variantValueType> _metaData;
    // Variables for a new feature in development, to be moved to other sections once in production
    std::unordered_map<std::string, variantValueType> _betaFeatures;

    class Parser;
};

}  // namespace sonata
}  // namespace bbp
