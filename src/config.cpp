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

#include <bbp/sonata/config.h>

#include <optional>
#include <regex>
#include <set>
#include <string>
#include <unordered_set>

#include <fmt/format.h>
#include <nlohmann/json.hpp>

#include "utils.h"
#include <filesystem>

// Add a specialization of adl_serializer to the nlohmann namespace for conversion from/to
// std::optional
namespace nlohmann {
template <typename T>
struct adl_serializer<std::optional<T>> {
    static void to_json(json& j, const std::optional<T>& opt) {
        if (opt == std::nullopt) {
            j = nullptr;
        } else {
            j = *opt;
        }
    }

    static void from_json(const json& j, std::optional<T>& opt) {
        if (j.is_null()) {
            opt = std::nullopt;
        } else {
            opt = j.get<T>();
        }
    }
};
}  // namespace nlohmann

namespace bbp {
namespace sonata {

NLOHMANN_JSON_SERIALIZE_ENUM(CircuitConfig::ConfigStatus,
                             {{CircuitConfig::ConfigStatus::invalid, nullptr},
                              {CircuitConfig::ConfigStatus::partial, "partial"},
                              {CircuitConfig::ConfigStatus::complete, "complete"}})

NLOHMANN_JSON_SERIALIZE_ENUM(SimulationConfig::Conditions::SpikeLocation,
                             {{SimulationConfig::Conditions::SpikeLocation::invalid, nullptr},
                              {SimulationConfig::Conditions::SpikeLocation::soma, "soma"},
                              {SimulationConfig::Conditions::SpikeLocation::AIS, "AIS"}})

NLOHMANN_JSON_SERIALIZE_ENUM(
    SimulationConfig::Run::IntegrationMethod,
    {{SimulationConfig::Run::IntegrationMethod::invalid, nullptr},
     {SimulationConfig::Run::IntegrationMethod::euler, "euler"},
     {SimulationConfig::Run::IntegrationMethod::crank_nicolson, "crank_nicolson"},
     {SimulationConfig::Run::IntegrationMethod::crank_nicolson_ion, "crank_nicolson_ion"}})

NLOHMANN_JSON_SERIALIZE_ENUM(SimulationConfig::Output::SpikesSortOrder,
                             {{SimulationConfig::Output::SpikesSortOrder::invalid, nullptr},
                              {SimulationConfig::Output::SpikesSortOrder::none, "none"},
                              {SimulationConfig::Output::SpikesSortOrder::by_id, "by_id"},
                              {SimulationConfig::Output::SpikesSortOrder::by_time, "by_time"}})

NLOHMANN_JSON_SERIALIZE_ENUM(SimulationConfig::Report::Sections,
                             {{SimulationConfig::Report::Sections::invalid, nullptr},
                              {SimulationConfig::Report::Sections::soma, "soma"},
                              {SimulationConfig::Report::Sections::axon, "axon"},
                              {SimulationConfig::Report::Sections::dend, "dend"},
                              {SimulationConfig::Report::Sections::apic, "apic"},
                              {SimulationConfig::Report::Sections::all, "all"}})
NLOHMANN_JSON_SERIALIZE_ENUM(SimulationConfig::Report::Type,
                             {{SimulationConfig::Report::Type::invalid, nullptr},
                              {SimulationConfig::Report::Type::compartment, "compartment"},
                              {SimulationConfig::Report::Type::lfp, "lfp"},
                              {SimulationConfig::Report::Type::summation, "summation"},
                              {SimulationConfig::Report::Type::synapse, "synapse"},
                              {SimulationConfig::Report::Type::compartment_set, "compartment_set"}})
NLOHMANN_JSON_SERIALIZE_ENUM(SimulationConfig::Report::Scaling,
                             {{SimulationConfig::Report::Scaling::invalid, nullptr},
                              {SimulationConfig::Report::Scaling::none, "none"},
                              {SimulationConfig::Report::Scaling::area, "area"}})
NLOHMANN_JSON_SERIALIZE_ENUM(SimulationConfig::Report::Compartments,
                             {{SimulationConfig::Report::Compartments::invalid, nullptr},
                              {SimulationConfig::Report::Compartments::center, "center"},
                              {SimulationConfig::Report::Compartments::all, "all"}})
NLOHMANN_JSON_SERIALIZE_ENUM(SimulationConfig::Report::Method,
                             {{SimulationConfig::Report::Method::invalid, nullptr},
                              {SimulationConfig::Report::Method::by_cell, "by_cell"},
                              {SimulationConfig::Report::Method::sum, "sum"}})

NLOHMANN_JSON_SERIALIZE_ENUM(
    SimulationConfig::InputBase::Module,
    {{SimulationConfig::InputBase::Module::invalid, nullptr},
     {SimulationConfig::InputBase::Module::linear, "linear"},
     {SimulationConfig::InputBase::Module::relative_linear, "relative_linear"},
     {SimulationConfig::InputBase::Module::pulse, "pulse"},
     {SimulationConfig::InputBase::Module::sinusoidal, "sinusoidal"},
     {SimulationConfig::InputBase::Module::subthreshold, "subthreshold"},
     {SimulationConfig::InputBase::Module::hyperpolarizing, "hyperpolarizing"},
     {SimulationConfig::InputBase::Module::synapse_replay, "synapse_replay"},
     {SimulationConfig::InputBase::Module::seclamp, "seclamp"},
     {SimulationConfig::InputBase::Module::noise, "noise"},
     {SimulationConfig::InputBase::Module::shot_noise, "shot_noise"},
     {SimulationConfig::InputBase::Module::relative_shot_noise, "relative_shot_noise"},
     {SimulationConfig::InputBase::Module::absolute_shot_noise, "absolute_shot_noise"},
     {SimulationConfig::InputBase::Module::ornstein_uhlenbeck, "ornstein_uhlenbeck"},
     {SimulationConfig::InputBase::Module::relative_ornstein_uhlenbeck,
      "relative_ornstein_uhlenbeck"},
     {SimulationConfig::InputBase::Module::spatially_uniform_e_field, "spatially_uniform_e_field"},
     {SimulationConfig::InputBase::Module::poisson, "poisson"},
     {SimulationConfig::InputBase::Module::replay, "replay"}})

NLOHMANN_JSON_SERIALIZE_ENUM(
    SimulationConfig::InputBase::InputType,
    {{SimulationConfig::InputBase::InputType::invalid, nullptr},
     {SimulationConfig::InputBase::InputType::spikes, "spikes"},
     {SimulationConfig::InputBase::InputType::extracellular_stimulation,
      "extracellular_stimulation"},
     {SimulationConfig::InputBase::InputType::current_clamp, "current_clamp"},
     {SimulationConfig::InputBase::InputType::voltage_clamp, "voltage_clamp"},
     {SimulationConfig::InputBase::InputType::conductance, "conductance"}})

NLOHMANN_JSON_SERIALIZE_ENUM(SimulatorType,
                             {
                                 {SimulatorType::invalid, nullptr},
                                 {SimulatorType::NEURON, "NEURON"},
                                 {SimulatorType::CORENEURON, "CORENEURON"},
                                 {SimulatorType::LEARNINGENGINE, "LearningEngine"},
                                 {SimulatorType::BRIAN2, "Brian2"},
                                 {SimulatorType::NEST, "NEST"},
                                 {SimulatorType::UNSPECIFIED, "unspecified"},
                             })

NLOHMANN_JSON_SERIALIZE_ENUM(
    SimulationConfig::ModificationBase::ModificationType,
    {{SimulationConfig::ModificationBase::ModificationType::invalid, nullptr},
     {SimulationConfig::ModificationBase::ModificationType::TTX, "ttx"},
     {SimulationConfig::ModificationBase::ModificationType::ConfigureAllSections,
      "configure_all_sections"},
     {SimulationConfig::ModificationBase::ModificationType::SectionList, "section_list"},
     {SimulationConfig::ModificationBase::ModificationType::Section, "section"},
     {SimulationConfig::ModificationBase::ModificationType::CompartmentSet, "compartment_set"}})

// { in C++14; one has to declare static constexpr members; this can go away in c++17
#define D(name) decltype(SimulationConfig::name) constexpr SimulationConfig::name;
D(Output::DEFAULT_outputDir)
D(Conditions::DEFAULT_randomizeGabaRiseTime)
D(Output::DEFAULT_logFile)
D(Run::DEFAULT_stimulusSeed)
D(Conditions::DEFAULT_spikeLocation)
D(Run::DEFAULT_ionchannelSeed)
D(Output::DEFAULT_sortOrder)
D(Run::DEFAULT_IntegrationMethod)
D(Conditions::DEFAULT_vInit)
D(Run::DEFAULT_minisSeed)
D(Output::DEFAULT_spikesFile)
D(Conditions::DEFAULT_celsius)
D(Run::DEFAULT_synapseSeed)
D(Run::DEFAULT_spikeThreshold)
#undef D
// }

namespace {
namespace fs = std::filesystem;

void raiseOnBiophysicalPopulationErrors(const std::string& population,
                                        const bbp::sonata::NodePopulationProperties& properties) {
    if (properties.morphologiesDir.empty() && properties.alternateMorphologyFormats.empty()) {
        throw SonataError(
            fmt::format("Node population '{}' is defined as 'biophysical' "
                        "but does not define 'morphologies_dir' or "
                        "'alternateMorphologyFormats'",
                        population));
    } else if (properties.biophysicalNeuronModelsDir.empty()) {
        throw SonataError(
            fmt::format("Node population '{}' is defined as 'biophysical' "
                        "but does not define 'biophysical_neuron_models_dir'",
                        population));
    }
}

void raiseOnVasculaturePopulationErrors(const std::string& population,
                                        const bbp::sonata::NodePopulationProperties& properties) {
    if (!properties.vasculatureFile.has_value() || properties.vasculatureFile.value().empty()) {
        throw SonataError(
            fmt::format("Node population '{}' is defined as 'vasculature' "
                        "but does not define 'vasculature_file",
                        population));
    } else if (!properties.vasculatureMesh.has_value() ||
               properties.vasculatureMesh.value().empty()) {
        throw SonataError(
            fmt::format("Node population '{}' is defined as 'vasculature' "
                        "but does not define 'vasculature_mesh",
                        population));
    }
}

void raiseOnAstrocytePopulationErrors(const std::string& population,
                                      const bbp::sonata::NodePopulationProperties& properties) {
    if (!properties.microdomainsFile.has_value() || properties.microdomainsFile.value().empty()) {
        throw SonataError(
            fmt::format("Node population '{}' is defined as 'astrocyte' "
                        "but does not define 'microdomains_file",
                        population));
    }
}

void raiseOnEndfootPopulationErrors(const std::string& population,
                                    const bbp::sonata::EdgePopulationProperties& properties) {
    if (!properties.endfeetMeshesFile.has_value() || properties.endfeetMeshesFile.value().empty()) {
        throw SonataError(
            fmt::format("Node population '{}' is defined as 'endfoot' "
                        "but does not define 'endfeet_meshes_file",
                        population));
    }
}

// The population types of a point neuron simulator: its circuits have only these types,
// and not those of the other simulators.
struct PointSimulatorTypes {
    const char* simulator;
    const char* nodeType;
    const char* edgeType;
};

constexpr PointSimulatorTypes NEST_TYPES{"NEST", "nest_point", "nest_chemical"};
constexpr PointSimulatorTypes BRIAN2_TYPES{"Brian2", "brian2_point", "brian2_synapse"};

template <typename PopulationProperties>
void raiseOnPointPopulationErrors(const PointSimulatorTypes& types,
                                  const std::string& kind,
                                  const std::string& population,
                                  const PopulationProperties& properties) {
    if (properties.pointNeuronModelsDir.empty()) {
        throw SonataError(
            fmt::format("{} population '{}' of type '{}' in a {} circuit "
                        "does not define 'point_neuron_models_dir'",
                        kind,
                        population,
                        properties.type,
                        types.simulator));
    }
}

void raiseOnUnsupportedPointType(const PointSimulatorTypes& types,
                                 const std::string& kind,
                                 const std::string& population,
                                 const std::string& type,
                                 const std::string& supportedTypes) {
    throw SonataError(
        fmt::format("{} population '{}' of type '{}' in a {} circuit is not supported, use {}",
                    kind,
                    population,
                    type,
                    types.simulator,
                    supportedTypes));
}

void raiseOnPointNodePopulationErrors(const PointSimulatorTypes& types,
                                      const std::string& population,
                                      const bbp::sonata::NodePopulationProperties& properties) {
    if (properties.type == types.nodeType) {
        raiseOnPointPopulationErrors(types, "Node", population, properties);
    } else if (properties.type != "virtual") {
        raiseOnUnsupportedPointType(types,
                                    "Node",
                                    population,
                                    properties.type,
                                    fmt::format("'{}' or 'virtual'", types.nodeType));
    }
}

void raiseOnPointEdgePopulationErrors(const PointSimulatorTypes& types,
                                      const std::string& population,
                                      const bbp::sonata::EdgePopulationProperties& properties) {
    if (properties.type == types.edgeType) {
        raiseOnPointPopulationErrors(types, "Edge", population, properties);
    } else {
        raiseOnUnsupportedPointType(
            types, "Edge", population, properties.type, fmt::format("'{}'", types.edgeType));
    }
}

template <typename PopulationType>
PopulationType getPopulationProperties(
    const std::string& populationName,
    const std::unordered_map<std::string, PopulationType>& populations) {
    auto it = populations.find(populationName);
    if (it == populations.end()) {
        throw SonataError(fmt::format("Could not find population '{}'", populationName));
    }

    return it->second;
}

template <typename PopulationType, typename PopulationPropertiesT>
PopulationType getPopulation(const std::string& populationName,
                             const std::unordered_map<std::string, PopulationPropertiesT>& src,
                             const Hdf5Reader& hdf5_reader) {
    const auto properties = getPopulationProperties(populationName, src);
    return PopulationType(properties.elementsPath,
                          properties.typesPath,
                          populationName,
                          hdf5_reader);
}

std::map<std::string, std::string> replaceVariables(std::map<std::string, std::string> variables) {
    constexpr size_t maxIterations = 10;

    bool anyChange = true;
    size_t iteration = 0;

    while (anyChange) {
        anyChange = false;
        auto variablesCopy = variables;

        for (const auto& vI : variables) {
            const auto& vIKey = vI.first;
            const auto& vIValue = vI.second;

            for (auto& vJ : variablesCopy) {
                auto& vJValue = vJ.second;
                const auto startPos = vJValue.find(vIKey);

                if (startPos != std::string::npos) {
                    vJValue.replace(startPos, vIKey.length(), vIValue);
                    anyChange = true;
                }
            }
        }
        variables = variablesCopy;

        if (++iteration == maxIterations) {
            throw SonataError(
                "Reached maximum allowed iterations in variable expansion, "
                "possibly infinite recursion.");
        }
    }

    return variables;
}

nlohmann::json inplaceExpandVariables(nlohmann::json& json,
                                      const std::map<std::string, std::string>& vars) {
    std::function<void(nlohmann::json&)> expand = [&](nlohmann::json& j) {
        if (j.is_string()) {
            auto valueStr = j.get<std::string>();
            for (const auto& var : vars) {
                auto pos = valueStr.find(var.first);
                if (pos != std::string::npos) {
                    valueStr.replace(pos, var.first.length(), var.second);
                    j = fs::path(valueStr).lexically_normal().string();
                }
            }
        } else if (j.is_object()) {
            for (auto& item : j.items()) {
                expand(item.value());
            }
        } else if (j.is_array()) {
            for (auto& val : j) {
                expand(val);
            }
        }
    };

    expand(json);
    return json;
}

using Variables = std::map<std::string, std::string>;

Variables readVariables(const nlohmann::json& json) {
    Variables variables;

    if (json.find("manifest") == json.end()) {
        return variables;
    }

    const auto& manifest = json["manifest"];

    const std::regex regexVariable(R"(\$[a-zA-Z0-9_]*)");

    for (auto it = manifest.begin(); it != manifest.end(); ++it) {
        const auto& name = it.key();

        if (std::regex_match(name, regexVariable)) {
            variables[name] = it.value();
        } else {
            throw SonataError(fmt::format("Invalid variable `{}`", name));
        }
    }

    return variables;
}

std::string toAbsolute(const fs::path& base, const fs::path& path) {
    const auto absolute = path.is_absolute() ? path : fs::absolute(base / path);
    return absolute.lexically_normal().string();
}

template <typename Type, std::enable_if_t<std::is_enum<Type>::value>* = nullptr>
void raiseIfInvalidEnum(const char* name,
                        const Type& buf,
                        const std::string& found_value,
                        std::true_type /* tag */) {
    if (buf == Type::invalid) {
        throw SonataError(fmt::format("Invalid value: '{}' for key '{}'", found_value, name));
    }
}

template <typename Type>
void raiseIfInvalidEnum(const char* /*unused*/,
                        const Type& /*unused*/,
                        const std::string& /*unused*/,
                        std::false_type /* tag */) { }

template <typename Type>
void parseMandatory(const nlohmann::json& it,
                    const char* name,
                    const std::string& section_name,
                    Type& buf) {
    const auto element = it.find(name);
    if (element == it.end()) {
        throw SonataError(fmt::format("Could not find '{}' in '{}'", name, section_name));
    }
    buf = element->get<Type>();

    raiseIfInvalidEnum(name, buf, element->dump(), std::is_enum<Type>());
}

template <typename Type>
void parseOptional(const nlohmann::json& it,
                   const char* name,
                   Type& buf,
                   std::optional<Type> default_value = std::nullopt) {
    const auto element = it.find(name);
    if (element != it.end()) {
        buf = element->get<Type>();
        raiseIfInvalidEnum(name, buf, element->dump(), std::is_enum<Type>());
    } else if (default_value != std::nullopt) {
        buf = default_value.value();
    }
}

void parseVariantType(const nlohmann::json& it, variantValueType& var) {
    switch (it.type()) {
    case nlohmann::json::value_t::boolean:
        var = it.get<bool>();
        break;
    case nlohmann::json::value_t::string:
        var = it.get<std::string>();
        break;
    case nlohmann::json::value_t::number_float:
        var = it.get<double>();
        break;
    case nlohmann::json::value_t::number_integer:
    case nlohmann::json::value_t::number_unsigned:
        var = it.get<int>();
        break;
    default:
        throw SonataError("Value type not supported");
    }
}


void parseInputsEFields(const nlohmann::json& it,
                        const std::string& section_name,
                        std::vector<SimulationConfig::EField>& buf,
                        double simDt) {
    const auto sectionIt = it.find("fields");
    if (sectionIt == it.end()) {
        throw SonataError(fmt::format("Could not find 'fields' in '{}'", section_name));
        return;
    }
    if (sectionIt->empty()) {
        throw SonataError(fmt::format("'fields' is empty in '{}'", section_name));
    }
    if (!sectionIt->is_array()) {
        throw SonataError(fmt::format("'fields' must be an array in '{}'", section_name));
    }
    buf.reserve(sectionIt->size());

    for (auto& fIt : sectionIt->items()) {
        const auto valueIt = fIt.value();
        const auto debugStr = fmt::format("{} fields", section_name);
        SimulationConfig::EField result;
        parseMandatory(valueIt, "Ex", debugStr, result.ex);
        parseMandatory(valueIt, "Ey", debugStr, result.ey);
        parseMandatory(valueIt, "Ez", debugStr, result.ez);
        parseOptional(valueIt, "frequency", result.frequency, {0.0});
        if (result.frequency < 0) {
            throw SonataError(fmt::format("'frequency' must be non-negative in '{}'", debugStr));
        }
        auto ny_freq = 1000 / (2 * simDt);
        if (result.frequency >= ny_freq) {
            throw SonataError(
                fmt::format("'frequency {}' must be less than the Nyquist frequency of the "
                            "simulation 1/(2*dt) = {} in '{}'",
                            result.frequency,
                            ny_freq,
                            debugStr));
        }
        parseOptional(valueIt, "phase", result.phase, {0.0});
        buf.push_back(std::move(result));
    }
}

SimulationConfig::Input parseInputModule(const nlohmann::json& valueIt,
                                         const SimulationConfig::InputBase::Module module,
                                         const std::string& basePath,
                                         const std::string& debugStr,
                                         double simDt) {
    using Module = SimulationConfig::InputBase::Module;

    const auto parseCommon = [&](auto& input) {
        input.module = module;
        parseMandatory(valueIt, "input_type", debugStr, input.inputType);
        parseMandatory(valueIt, "delay", debugStr, input.delay);
        parseMandatory(valueIt, "duration", debugStr, input.duration);

        parseOptional(valueIt, "node_set", input.nodeSet);
        parseOptional(valueIt, "compartment_set", input.compartmentSet);

        if (input.nodeSet.has_value() && input.compartmentSet.has_value()) {
            throw SonataError("`node_set` is not allowed if `compartment_set` is set in " +
                              debugStr);
        } else if (!input.nodeSet.has_value() && !input.compartmentSet.has_value()) {
            throw SonataError("One of `node_set` or `compartment_set` need to have a value in " +
                              debugStr);
        }
        if (input.duration < 0) {
            throw SonataError("`duration` must be non-negative in " + debugStr);
        }
    };

    switch (module) {
    case Module::linear: {
        SimulationConfig::InputLinear ret;
        parseCommon(ret);
        parseMandatory(valueIt, "amp_start", debugStr, ret.ampStart);
        parseOptional(valueIt, "amp_end", ret.ampEnd, {ret.ampStart});
        parseOptional(valueIt,
                      "represents_physical_electrode",
                      ret.representsPhysicalElectrode,
                      {false});
        return ret;
    }
    case Module::relative_linear: {
        SimulationConfig::InputRelativeLinear ret;
        parseCommon(ret);
        parseMandatory(valueIt, "percent_start", debugStr, ret.percentStart);
        parseOptional(valueIt, "percent_end", ret.percentEnd, {ret.percentStart});
        parseOptional(valueIt,
                      "represents_physical_electrode",
                      ret.representsPhysicalElectrode,
                      {false});
        return ret;
    }
    case Module::pulse: {
        SimulationConfig::InputPulse ret;
        parseCommon(ret);
        parseMandatory(valueIt, "amp_start", debugStr, ret.ampStart);
        parseMandatory(valueIt, "width", debugStr, ret.width);
        parseMandatory(valueIt, "frequency", debugStr, ret.frequency);
        parseOptional(valueIt,
                      "represents_physical_electrode",
                      ret.representsPhysicalElectrode,
                      {false});
        return ret;
    }
    case Module::sinusoidal: {
        SimulationConfig::InputSinusoidal ret;
        parseCommon(ret);
        parseMandatory(valueIt, "amp_start", debugStr, ret.ampStart);
        parseMandatory(valueIt, "frequency", debugStr, ret.frequency);
        parseOptional(valueIt, "dt", ret.dt, {0.025});
        parseOptional(valueIt,
                      "represents_physical_electrode",
                      ret.representsPhysicalElectrode,
                      {false});
        return ret;
    }
    case Module::subthreshold: {
        SimulationConfig::InputSubthreshold ret;
        parseCommon(ret);
        parseMandatory(valueIt, "percent_less", debugStr, ret.percentLess);
        parseOptional(valueIt,
                      "represents_physical_electrode",
                      ret.representsPhysicalElectrode,
                      {false});
        return ret;
    }
    case Module::noise: {
        SimulationConfig::InputNoise ret;
        parseCommon(ret);
        parseOptional(valueIt, "mean", ret.mean);
        parseOptional(valueIt, "mean_percent", ret.meanPercent);

        if (ret.mean.has_value() && ret.meanPercent.has_value()) {
            throw SonataError("Both `mean` or `mean_percent` have values in " + debugStr);
        } else if (!ret.mean.has_value() && !ret.meanPercent.has_value()) {
            throw SonataError("One of `mean` or `mean_percent` need to have a value in " +
                              debugStr);
        }

        parseOptional(valueIt, "variance", ret.variance);
        parseOptional(valueIt,
                      "represents_physical_electrode",
                      ret.representsPhysicalElectrode,
                      {false});
        return ret;
    }
    case Module::shot_noise: {
        SimulationConfig::InputShotNoise ret;
        parseCommon(ret);
        parseMandatory(valueIt, "rise_time", debugStr, ret.riseTime);
        parseMandatory(valueIt, "decay_time", debugStr, ret.decayTime);
        parseOptional(valueIt, "random_seed", ret.randomSeed);
        parseOptional(valueIt, "reversal", ret.reversal, {0.0});
        parseOptional(valueIt, "dt", ret.dt, {0.25});
        parseOptional(valueIt,
                      "represents_physical_electrode",
                      ret.representsPhysicalElectrode,
                      {false});
        parseMandatory(valueIt, "rate", debugStr, ret.rate);
        parseMandatory(valueIt, "amp_mean", debugStr, ret.ampMean);
        parseMandatory(valueIt, "amp_var", debugStr, ret.ampVar);
        return ret;
    }
    case Module::relative_shot_noise: {
        SimulationConfig::InputRelativeShotNoise ret;
        parseCommon(ret);

        parseMandatory(valueIt, "rise_time", debugStr, ret.riseTime);
        parseMandatory(valueIt, "decay_time", debugStr, ret.decayTime);
        parseOptional(valueIt, "random_seed", ret.randomSeed);
        parseOptional(valueIt, "reversal", ret.reversal, {0.0});
        parseOptional(valueIt, "dt", ret.dt, {0.25});
        parseOptional(valueIt,
                      "represents_physical_electrode",
                      ret.representsPhysicalElectrode,
                      {false});
        parseMandatory(valueIt, "mean_percent", debugStr, ret.meanPercent);
        parseMandatory(valueIt, "sd_percent", debugStr, ret.sdPercent);
        parseOptional(valueIt, "relative_skew", ret.relativeSkew, {0.5});
        return ret;
    }
    case Module::absolute_shot_noise: {
        SimulationConfig::InputAbsoluteShotNoise ret;
        parseCommon(ret);

        parseMandatory(valueIt, "rise_time", debugStr, ret.riseTime);
        parseMandatory(valueIt, "decay_time", debugStr, ret.decayTime);
        parseOptional(valueIt, "random_seed", ret.randomSeed);
        parseOptional(valueIt, "reversal", ret.reversal, {0.0});
        parseOptional(valueIt, "dt", ret.dt, {0.25});
        parseOptional(valueIt,
                      "represents_physical_electrode",
                      ret.representsPhysicalElectrode,
                      {false});
        parseMandatory(valueIt, "mean", debugStr, ret.mean);
        parseMandatory(valueIt, "sigma", debugStr, ret.sigma);
        parseOptional(valueIt, "relative_skew", ret.relativeSkew, {0.5});
        return ret;
    }
    case Module::hyperpolarizing: {
        SimulationConfig::InputHyperpolarizing ret;
        parseCommon(ret);
        parseOptional(valueIt,
                      "represents_physical_electrode",
                      ret.representsPhysicalElectrode,
                      {false});
        return ret;
    }
    case Module::synapse_replay: {
        SimulationConfig::InputSynapseReplay ret;
        parseCommon(ret);
        parseMandatory(valueIt, "spike_file", debugStr, ret.spikeFile);
        ret.spikeFile = toAbsolute(basePath, ret.spikeFile);
        const auto extension = fs::path(ret.spikeFile).extension().string();
        if (extension != ".h5") {
            throw SonataError("Replay spike_file should be a SONATA h5 file");
        }
        return ret;
    }
    case Module::seclamp: {
        SimulationConfig::InputSeclamp ret;
        parseCommon(ret);
        parseMandatory(valueIt, "voltage", debugStr, ret.voltage);
        parseOptional(valueIt, "series_resistance", ret.seriesResistance, {0.01});
        parseOptional(valueIt, "duration_levels", ret.durationLevels, {});
        parseOptional(valueIt, "voltage_levels", ret.voltageLevels, {});
        if (ret.delay > 0) {
            throw SonataError("`delay` is not applicable to SEClamp, must be zero in " + debugStr);
        }
        if (ret.durationLevels.size() != ret.voltageLevels.size()) {
            throw SonataError("`duration_levels` and `voltage_levels` must have the same size in " +
                              debugStr);
        }
        if (!ret.durationLevels.empty() && std::any_of(ret.durationLevels.begin(),
                                                       ret.durationLevels.end(),
                                                       [](double val) { return val < 0; })) {
            throw SonataError("`duration_levels` must contain only non-negative values in " +
                              debugStr);
        }
        double sum = std::accumulate(ret.durationLevels.begin(), ret.durationLevels.end(), 0.0);
        double tol = std::numeric_limits<double>::epsilon() * std::max(sum, ret.duration);
        if (sum > ret.duration + tol) {
            throw SonataError("Sum of `duration_levels` must not exceed the total `duration` in " +
                              debugStr);
        }

        return ret;
    }
    case Module::ornstein_uhlenbeck: {
        SimulationConfig::InputOrnsteinUhlenbeck ret;
        parseCommon(ret);
        parseMandatory(valueIt, "tau", debugStr, ret.tau);
        parseOptional(valueIt, "reversal", ret.reversal, {0.0});
        parseOptional(valueIt, "random_seed", ret.randomSeed);
        parseOptional(valueIt, "dt", ret.dt, {0.25});
        parseOptional(valueIt,
                      "represents_physical_electrode",
                      ret.representsPhysicalElectrode,
                      {false});

        parseMandatory(valueIt, "mean", debugStr, ret.mean);
        parseMandatory(valueIt, "sigma", debugStr, ret.sigma);
        return ret;
    }
    case Module::relative_ornstein_uhlenbeck: {
        SimulationConfig::InputRelativeOrnsteinUhlenbeck ret;
        parseCommon(ret);
        parseMandatory(valueIt, "tau", debugStr, ret.tau);
        parseOptional(valueIt, "reversal", ret.reversal, {0.0});
        parseOptional(valueIt, "random_seed", ret.randomSeed);
        parseOptional(valueIt, "dt", ret.dt, {0.25});
        parseOptional(valueIt,
                      "represents_physical_electrode",
                      ret.representsPhysicalElectrode,
                      {false});

        parseMandatory(valueIt, "mean_percent", debugStr, ret.meanPercent);
        parseMandatory(valueIt, "sd_percent", debugStr, ret.sdPercent);
        return ret;
    }
    case Module::spatially_uniform_e_field: {
        SimulationConfig::InputSpatiallyUniformEField ret;
        parseCommon(ret);
        parseOptional(valueIt, "ramp_up_time", ret.rampUpTime, {0.0});
        parseOptional(valueIt, "ramp_down_time", ret.rampDownTime, {0.0});
        parseInputsEFields(valueIt, debugStr, ret.fields, simDt);
        return ret;
    }
    case Module::poisson: {
        SimulationConfig::InputPoissonSpike ret;
        parseCommon(ret);
        parseMandatory(valueIt, "rate", debugStr, ret.rate);
        parseMandatory(valueIt, "weight", debugStr, ret.weight);
        return ret;
    }
    case Module::replay: {
        SimulationConfig::InputReplay ret;
        parseCommon(ret);
        parseMandatory(valueIt, "path", debugStr, ret.path);
        ret.path = toAbsolute(basePath, ret.path);

        parseMandatory(valueIt, "interpolate", debugStr, ret.interpolate);
        return ret;
    }
    default:
        throw SonataError("Unknown module for the input_type in " + debugStr);
    }
}

void parseConditionsMechanisms(
    const nlohmann::json& it,
    std::unordered_map<std::string, std::unordered_map<std::string, variantValueType>>& buf) {
    const auto mechIt = it.find("mechanisms");
    if (mechIt == it.end()) {
        return;
    }
    for (auto& scopeIt : mechIt->items()) {
        std::unordered_map<std::string, variantValueType> map_vars;
        for (auto& varIt : scopeIt.value().items()) {
            variantValueType res_val;
            parseVariantType(varIt.value(), res_val);
            map_vars.insert({varIt.key(), res_val});
        }
        buf.insert({scopeIt.key(), map_vars});
    }
}

void parseConditionsModifications(const nlohmann::json& it,
                                  std::vector<SimulationConfig::Modification>& buf) {
    const auto sectionIt = it.find("modifications");
    if (sectionIt == it.end() || sectionIt->is_null()) {
        return;
    }
    if (!sectionIt->is_array()) {
        throw SonataError("`modifications` must be an array");
    }
    buf.reserve(sectionIt->size());
    std::unordered_set<std::string> uniqueNames;

    for (auto& mIt : sectionIt->items()) {
        const auto valueIt = mIt.value();
        const auto debugStr = fmt::format("modification {}", mIt.key());

        SimulationConfig::ModificationBase::ModificationType type;
        std::string modificationName;
        parseMandatory(valueIt, "type", debugStr, type);
        parseMandatory(valueIt, "name", debugStr, modificationName);
        if (!uniqueNames.insert(modificationName).second) {
            throw SonataError("Duplicate name '" + modificationName + "' in 'modifications'");
        }

        switch (type) {
        case SimulationConfig::ModificationBase::ModificationType::TTX: {
            SimulationConfig::ModificationTTX result;
            result.type = type;
            result.name = modificationName;
            parseMandatory(valueIt, "node_set", debugStr, result.nodeSet);
            buf.push_back(std::move(result));
            break;
        }
        case SimulationConfig::ModificationBase::ModificationType::ConfigureAllSections: {
            SimulationConfig::ModificationConfigureAllSections result;
            result.type = type;
            result.name = modificationName;
            parseMandatory(valueIt, "node_set", debugStr, result.nodeSet);
            parseMandatory(valueIt, "section_configure", debugStr, result.sectionConfigure);
            buf.push_back(std::move(result));
            break;
        }
        case SimulationConfig::ModificationBase::ModificationType::SectionList: {
            SimulationConfig::ModificationSectionList result;
            result.type = type;
            result.name = modificationName;
            parseMandatory(valueIt, "node_set", debugStr, result.nodeSet);
            parseMandatory(valueIt, "section_configure", debugStr, result.sectionConfigure);
            buf.push_back(std::move(result));
            break;
        }
        case SimulationConfig::ModificationBase::ModificationType::Section: {
            SimulationConfig::ModificationSection result;
            result.type = type;
            result.name = modificationName;
            parseMandatory(valueIt, "node_set", debugStr, result.nodeSet);
            parseMandatory(valueIt, "section_configure", debugStr, result.sectionConfigure);
            buf.push_back(std::move(result));
            break;
        }
        case SimulationConfig::ModificationBase::ModificationType::CompartmentSet: {
            SimulationConfig::ModificationCompartmentSet result;
            result.type = type;
            result.name = modificationName;
            std::string hasNodeSetDefined;
            parseMandatory(valueIt, "compartment_set", debugStr, result.compartmentSet);
            parseMandatory(valueIt, "section_configure", debugStr, result.sectionConfigure);

            std::string nodeSetDefined;
            parseOptional(valueIt, "node_set", nodeSetDefined);
            if (!nodeSetDefined.empty()) {
                std::cout
                    << "WARNING: ignoring 'node_set' key defined in compartment set modification: "
                    << result.name << std::endl;
            }

            buf.push_back(std::move(result));
            break;
        }

        default:
            throw SonataError("Unknown modification type in " + debugStr +
                              "\nPlease check for updated libsonata version.");
        }
    }
}

}  // namespace

class CircuitConfig::Parser
{
  public:
    Parser(const std::string& contents, const std::string& basePath)
        : _basePath(fs::absolute(fs::path(basePath))) {
        _json = nlohmann::json::parse(contents);
        const auto vars = replaceVariables(readVariables(_json));
        inplaceExpandVariables(_json, vars);
    }

    template <typename T>
    T getJSONValue(const nlohmann::json& json,
                   const std::string& key,
                   const T& defaultValue = T()) const {
        auto it = json.find(key);
        if (it != json.end() && !it->is_null()) {
            return it.value().get<T>();
        }

        return defaultValue;
    }

    std::optional<std::string> getOptionalJSONPath(const nlohmann::json& json,
                                                   const std::string& key) const {
        auto value = getJSONValue<std::string>(json, key);
        if (!value.empty()) {
            return toAbsolute(_basePath, value);
        }

        return std::nullopt;
    }

    std::string getJSONPath(const nlohmann::json& json,
                            const std::string& key,
                            const std::string& defaultValue = std::string()) const {
        auto value = getJSONValue<std::string>(json, key);
        if (!value.empty()) {
            return toAbsolute(_basePath, value);
        }

        return defaultValue;
    }

    ConfigStatus getCircuitConfigStatus() const {
        if (_json.find("metadata") == _json.end()) {
            return ConfigStatus::complete;
        }
        const auto& metadata = _json.at("metadata");
        const auto res = getJSONValue<ConfigStatus>(metadata, "status", {ConfigStatus::complete});

        if (res == ConfigStatus::invalid) {
            throw SonataError("Invalid value for `metadata::ConfigStatus` in config");
        }

        return res;
    }

    nlohmann::json getSubNetworkJson(const std::string& prefix,
                                     CircuitConfig::ConfigStatus ConfigStatus) const {
        // Fail if no network entry is defined
        if (_json.find("networks") == _json.end()) {
            if (ConfigStatus == CircuitConfig::ConfigStatus::complete) {
                throw SonataError("Error parsing config: `networks` not specified");
            } else {
                return {};
            }
        }

        const auto& networks = _json.at("networks");

        const std::string component = prefix + "s";
        if (networks.find(component) == networks.end()) {
            if (ConfigStatus == CircuitConfig::ConfigStatus::complete) {
                throw SonataError(
                    fmt::format("Error parsing networks config: '{}' not specified", component));
            } else {
                return {};
            }
        }

        return networks.at(component);
    }

    std::string getNodeSetsPath() const {
        // Retrieve node sets file, if any
        if (_json.find("node_sets_file") != _json.end()) {
            return toAbsolute(_basePath, _json["node_sets_file"]);
        }

        return {};
    }

    CircuitConfig::Components parseDefaultComponents() const {
        CircuitConfig::Components result;

        if (_json.find("components") == _json.end()) {
            return result;
        }

        const auto& components = _json.at("components");

        result.morphologiesDir = getJSONPath(components, "morphologies_dir");

        const auto alternateMorphoDir = components.find("alternate_morphologies");
        if (alternateMorphoDir != components.end()) {
            for (auto it = alternateMorphoDir->begin(); it != alternateMorphoDir->end(); ++it) {
                result.alternateMorphologiesDir[it.key()] = toAbsolute(_basePath, it.value());
            }
        }

        result.biophysicalNeuronModelsDir = getJSONPath(components,
                                                        "biophysical_neuron_models_dir");

        result.pointNeuronModelsDir = getJSONPath(components, "point_neuron_models_dir");

        result.mechanismsDir = getJSONPath(components, "mechanisms_dir");

        result.modelsDir = getJSONPath(components, "models_dir");

        result.vasculatureFile = getOptionalJSONPath(components, "vasculature_file");
        result.vasculatureMesh = getOptionalJSONPath(components, "vasculature_mesh");
        result.endfeetMeshesFile = getOptionalJSONPath(components, "endfeet_meshes_file");
        result.microdomainsFile = getOptionalJSONPath(components, "microdomains_file");
        result.spineMorphologiesDir = getOptionalJSONPath(components, "spine_morphologies_dir");

        return result;
    }

    template <typename PopulationPropertiesT>
    void updateDefaultProperties(PopulationPropertiesT& component,
                                 const std::string& defaultType,
                                 const CircuitConfig::Components& defaultComponents) {
        if (component.type.empty()) {
            component.type = defaultType;
        }

        if (component.alternateMorphologyFormats.empty()) {
            component.alternateMorphologyFormats = defaultComponents.alternateMorphologiesDir;
        }

        if (component.biophysicalNeuronModelsDir.empty()) {
            component.biophysicalNeuronModelsDir = defaultComponents.biophysicalNeuronModelsDir;
        }

        if (component.pointNeuronModelsDir.empty()) {
            component.pointNeuronModelsDir = defaultComponents.pointNeuronModelsDir;
        }

        if (component.mechanismsDir.empty()) {
            component.mechanismsDir = defaultComponents.mechanismsDir;
        }

        if (component.modelsDir.empty()) {
            component.modelsDir = defaultComponents.modelsDir;
        }

        if (component.morphologiesDir.empty()) {
            component.morphologiesDir = defaultComponents.morphologiesDir;
        }
    }

    void updateDefaultNodeProperties(std::unordered_map<std::string, NodePopulationProperties>& map,
                                     const std::string& defaultType,
                                     const CircuitConfig::Components& defaultComponents) {
        for (auto& entry : map) {
            auto& component = entry.second;
            updateDefaultProperties(component, defaultType, defaultComponents);

            if (!component.vasculatureFile) {
                component.vasculatureFile = defaultComponents.vasculatureFile;
            }

            if (!component.vasculatureMesh) {
                component.vasculatureMesh = defaultComponents.vasculatureMesh;
            }

            if (!component.microdomainsFile) {
                component.microdomainsFile = defaultComponents.microdomainsFile;
            }
        }
    }

    void updateDefaultEdgeProperties(std::unordered_map<std::string, EdgePopulationProperties>& map,
                                     const std::string& defaultType,
                                     const CircuitConfig::Components& defaultComponents) {
        for (auto& entry : map) {
            auto& component = entry.second;
            updateDefaultProperties(component, defaultType, defaultComponents);

            if (!component.endfeetMeshesFile) {
                component.endfeetMeshesFile = defaultComponents.endfeetMeshesFile;
            }
            if (!component.spineMorphologiesDir) {
                component.spineMorphologiesDir = defaultComponents.spineMorphologiesDir;
            }
        }
    }

    SimulatorType parseTargetSimulator() const {
        SimulatorType val = SimulatorType::NEURON;
        parseOptional(_json, "target_simulator", val, {SimulatorType::NEURON});
        return val;
    }

    template <typename JSON>
    std::tuple<std::string, std::string> parseSubNetworks(const std::string& prefix,
                                                          const JSON& value) const {
        const std::string elementsFile = prefix + "s_file";
        auto h5File = getJSONPath(value, elementsFile);

        if (h5File.empty()) {
            throw SonataError(
                fmt::format("'{}' network do not define '{}' entry", prefix, elementsFile));
        }

        const std::string typesFile = prefix + "_types_file";
        auto csvFile = getJSONPath(value, typesFile);

        return {h5File, csvFile};
    }

    template <typename PopulationProperties, typename Func>
    std::unordered_map<std::string, PopulationProperties> parsePopulationProperties(
        const std::string& prefix, CircuitConfig::ConfigStatus status, const Func& parser) const {
        const auto& network = getSubNetworkJson(prefix, status);

        std::unordered_map<std::string, PopulationProperties> output;

        for (const auto& subnetwork : network) {
            std::string elementsPath;
            std::string typesPath;
            std::tie(elementsPath, typesPath) = parseSubNetworks(prefix, subnetwork);

            const auto populationsIt = subnetwork.find("populations");
            if (populationsIt == subnetwork.end()) {
                continue;
            }

            for (auto it = populationsIt->begin(); it != populationsIt->end(); ++it) {
                const auto& popData = it.value();

                if (output.find(it.key()) != output.end()) {
                    throw SonataError(fmt::format("Population {} is declared twice", it.key()));
                }

                PopulationProperties& popProperties = output[it.key()];

                popProperties.elementsPath = elementsPath;
                popProperties.typesPath = typesPath;

                popProperties.type = getJSONValue<std::string>(popData, "type");
                popProperties.morphologiesDir = getJSONPath(popData, "morphologies_dir");
                popProperties.biophysicalNeuronModelsDir =
                    getJSONPath(popData, "biophysical_neuron_models_dir");
                popProperties.pointNeuronModelsDir = getJSONPath(popData,
                                                                 "point_neuron_models_dir");
                popProperties.mechanismsDir = getJSONPath(popData, "mechanisms_dir");
                popProperties.modelsDir = getJSONPath(popData, "models_dir");

                // Overwrite those specified, if any
                const auto altMorphoDir = popData.find("alternate_morphologies");
                if (altMorphoDir != popData.end()) {
                    for (auto it = altMorphoDir->begin(); it != altMorphoDir->end(); ++it) {
                        popProperties.alternateMorphologyFormats[it.key()] = toAbsolute(_basePath,
                                                                                        it.value());
                    }
                }

                parser(popProperties, popData);
            }
        }

        return output;
    }

    std::unordered_map<std::string, NodePopulationProperties> parseNodePopulations(
        CircuitConfig::ConfigStatus status) const {
        return parsePopulationProperties<NodePopulationProperties>(
            "node",
            status,
            [&](NodePopulationProperties& popProperties, const nlohmann::json& popData) {
                popProperties.spatialSegmentIndexDir = getJSONPath(popData,
                                                                   "spatial_segment_index_dir");
                popProperties.vasculatureFile = getOptionalJSONPath(popData, "vasculature_file");
                popProperties.vasculatureMesh = getOptionalJSONPath(popData, "vasculature_mesh");
                popProperties.microdomainsFile = getOptionalJSONPath(popData, "microdomains_file");
            });
    }

    std::unordered_map<std::string, EdgePopulationProperties> parseEdgePopulations(
        CircuitConfig::ConfigStatus status) const {
        return parsePopulationProperties<EdgePopulationProperties>(
            "edge",
            status,
            [&](EdgePopulationProperties& popProperties, const nlohmann::json& popData) {
                popProperties.spatialSynapseIndexDir = getJSONPath(popData,
                                                                   "spatial_synapse_index_dir");
                popProperties.endfeetMeshesFile = getOptionalJSONPath(popData,
                                                                      "endfeet_meshes_file");
                popProperties.spineMorphologiesDir = getOptionalJSONPath(popData,
                                                                         "spine_morphologies_dir");
            });
    }

    std::string getExpandedJSON() const {
        return _json.dump();
    }

  private:
    const fs::path _basePath;
    nlohmann::json _json;
};

CircuitConfig::CircuitConfig(const std::string& contents, const std::string& basePath) {
    Parser parser(contents, basePath);

    _expandedJSON = parser.getExpandedJSON();
    _status = parser.getCircuitConfigStatus();

    _nodeSetsFile = parser.getNodeSetsPath();

    _nodePopulationProperties = parser.parseNodePopulations(_status);
    _edgePopulationProperties = parser.parseEdgePopulations(_status);
    _targetSimulator = parser.parseTargetSimulator();

    Components defaultComponents = parser.parseDefaultComponents();

    parser.updateDefaultNodeProperties(_nodePopulationProperties, "biophysical", defaultComponents);
    parser.updateDefaultEdgeProperties(_edgePopulationProperties, "chemical", defaultComponents);

    if (getCircuitConfigStatus() == ConfigStatus::complete) {
        const auto* pointTypes = _targetSimulator == SimulatorType::NEST     ? &NEST_TYPES
                                 : _targetSimulator == SimulatorType::BRIAN2 ? &BRIAN2_TYPES
                                                                             : nullptr;
        for (const auto& it : _nodePopulationProperties) {
            const auto& population = it.first;
            const auto& properties = it.second;
            if (pointTypes != nullptr) {
                raiseOnPointNodePopulationErrors(*pointTypes, population, properties);
            } else if (properties.type == "biophysical") {
                raiseOnBiophysicalPopulationErrors(population, properties);
            } else if (properties.type == "vasculature") {
                raiseOnVasculaturePopulationErrors(population, properties);
            } else if (properties.type == "astrocyte") {
                raiseOnAstrocytePopulationErrors(population, properties);
            }
        }

        for (const auto& it : _edgePopulationProperties) {
            const auto& population = it.first;
            const auto& properties = it.second;
            if (pointTypes != nullptr) {
                raiseOnPointEdgePopulationErrors(*pointTypes, population, properties);
            } else if (properties.type == "endfoot") {
                raiseOnEndfootPopulationErrors(population, properties);
            }
        }
    }
}

CircuitConfig CircuitConfig::fromFile(const std::string& path) {
    return {readFile(path), fs::absolute(fs::path(path)).parent_path()};
}

CircuitConfig::ConfigStatus CircuitConfig::getCircuitConfigStatus() const {
    return _status;
}

const std::string& CircuitConfig::getNodeSetsPath() const {
    return _nodeSetsFile;
}

std::set<std::string> CircuitConfig::listNodePopulations() const {
    return getMapKeys(_nodePopulationProperties);
}

NodePopulation CircuitConfig::getNodePopulation(const std::string& name) const {
    return getNodePopulation(name, Hdf5Reader());
}

NodePopulation CircuitConfig::getNodePopulation(const std::string& name,
                                                const Hdf5Reader& hdf5_reader) const {
    return getPopulation<NodePopulation>(name, _nodePopulationProperties, hdf5_reader);
}

std::set<std::string> CircuitConfig::listEdgePopulations() const {
    return getMapKeys(_edgePopulationProperties);
}

EdgePopulation CircuitConfig::getEdgePopulation(const std::string& name) const {
    return getPopulation<EdgePopulation>(name, _edgePopulationProperties, Hdf5Reader());
}

EdgePopulation CircuitConfig::getEdgePopulation(const std::string& name,
                                                const Hdf5Reader& hdf5_reader) const {
    return getPopulation<EdgePopulation>(name, _edgePopulationProperties, hdf5_reader);
}

NodePopulationProperties CircuitConfig::getNodePopulationProperties(const std::string& name) const {
    return getPopulationProperties(name, _nodePopulationProperties);
}

EdgePopulationProperties CircuitConfig::getEdgePopulationProperties(const std::string& name) const {
    return getPopulationProperties(name, _edgePopulationProperties);
}

const std::string& CircuitConfig::getExpandedJSON() const {
    return _expandedJSON;
}

const SimulatorType& CircuitConfig::getTargetSimulator() const {
    return _targetSimulator;
}

class SimulationConfig::Parser
{
  public:
    Parser(const std::string& content, const std::string& basePath)
        : _basePath(fs::absolute(fs::path(basePath)).lexically_normal())
        , _orderedJson(nlohmann::ordered_json::parse(content)) {
        // Parse manifest section and expand JSON string
        _json = parseJSONRejectDuplicateKeys(content);
        const auto vars = replaceVariables(readVariables(_json));
        inplaceExpandVariables(_json, vars);
    }

    SimulationConfig::Run parseRun() const {
        const auto runIt = _json.find("run");
        if (runIt == _json.end()) {
            throw SonataError("Could not find 'run' section");
        }

        SimulationConfig::Run result{};
        parseMandatory(*runIt, "tstop", "run", result.tstop);
        parseMandatory(*runIt, "dt", "run", result.dt);
        parseMandatory(*runIt, "random_seed", "run", result.randomSeed);
        parseOptional(*runIt,
                      "spike_threshold",
                      result.spikeThreshold,
                      {Run::DEFAULT_spikeThreshold});
        parseOptional(*runIt,
                      "integration_method",
                      result.integrationMethod,
                      {Run::DEFAULT_IntegrationMethod});
        parseOptional(*runIt, "stimulus_seed", result.stimulusSeed, {Run::DEFAULT_stimulusSeed});
        parseOptional(*runIt,
                      "ionchannel_seed",
                      result.ionchannelSeed,
                      {Run::DEFAULT_ionchannelSeed});
        parseOptional(*runIt, "minis_seed", result.minisSeed, {Run::DEFAULT_minisSeed});
        parseOptional(*runIt, "synapse_seed", result.synapseSeed, {Run::DEFAULT_synapseSeed});

        if (runIt->find("electrodes_file") != runIt->end()) {
            throw SonataError(
                "Field 'electrodes_file' is no longer valid in the 'run' section. "
                "Please specify 'electrodes_file' in each LFP report block instead.");
        }

        return result;
    }

    SimulationConfig::Output parseOutput() const {
        SimulationConfig::Output result{};

        const auto outputIt = _json.find("output");
        if (outputIt == _json.end()) {
            result.outputDir = toAbsolute(_basePath, result.outputDir);
            result.spikesFile = toAbsolute(result.outputDir, result.spikesFile);
            return result;
        }
        parseOptional(*outputIt, "output_dir", result.outputDir, {Output::DEFAULT_outputDir});
        parseOptional(*outputIt, "log_file", result.logFile, {Output::DEFAULT_logFile});
        parseOptional(*outputIt, "spikes_file", result.spikesFile, {Output::DEFAULT_spikesFile});
        parseOptional(*outputIt,
                      "spikes_sort_order",
                      result.sortOrder,
                      {Output::DEFAULT_sortOrder});

        result.outputDir = toAbsolute(_basePath, result.outputDir);
        result.spikesFile = toAbsolute(result.outputDir, result.spikesFile);
        if (!result.logFile.empty()) {
            result.logFile = toAbsolute(result.outputDir, result.logFile);
        }

        return result;
    }

    SimulationConfig::Conditions parseConditions() const {
        SimulationConfig::Conditions result;

        const auto conditionsIt = _json.find("conditions");
        if (conditionsIt == _json.end()) {
            return result;
        }
        parseOptional(*conditionsIt, "celsius", result.celsius, {Conditions::DEFAULT_celsius});
        parseOptional(*conditionsIt, "v_init", result.vInit, {Conditions::DEFAULT_vInit});
        parseOptional(*conditionsIt,
                      "spike_location",
                      result.spikeLocation,
                      {Conditions::DEFAULT_spikeLocation});
        parseOptional(*conditionsIt, "extracellular_calcium", result.extracellularCalcium);
        parseOptional(*conditionsIt,
                      "randomize_gaba_rise_time",
                      result.randomizeGabaRiseTime,
                      {Conditions::DEFAULT_randomizeGabaRiseTime});
        parseConditionsMechanisms(*conditionsIt, result.mechanisms);
        parseConditionsModifications(*conditionsIt, result.modifications);
        return result;
    }

    ReportMap parseReports(const SimulationConfig::Output& output) const {
        ReportMap result;

        const auto reportsIt = _json.find("reports");
        if (reportsIt == _json.end()) {
            return result;
        }

        for (auto it = reportsIt->begin(); it != reportsIt->end(); ++it) {
            auto& report = result[it.key()];
            const auto& valueIt = it.value();
            const std::string debugStr = "report " + it.key();

            parseOptional(valueIt, "cells", report.cells, parseNodeSet());
            parseMandatory(valueIt, "type", debugStr, report.type);
            if (report.type == Report::Type::compartment_set) {
                parseMandatory(valueIt, "compartment_set", debugStr, report.compartment_set);
                if (valueIt.find("sections") != valueIt.end()) {
                    throw SonataError(
                        "Field 'sections' is not allowed for reports of type 'compartment_set'.");
                }
                if (report.type == Report::Type::compartment_set &&
                    valueIt.find("compartments") != valueIt.end()) {
                    throw SonataError(
                        "Field 'compartments' is not allowed for reports of type "
                        "'compartment_set'.");
                }
            } else {
                if (valueIt.find("compartment_set") != valueIt.end()) {
                    throw SonataError(
                        "Field 'compartment_set' is not allowed for reports of type "
                        "'compartment_set'.");
                }
            }
            parseOptional(valueIt,
                          "sections",
                          report.sections,
                          {report.type == Report::Type::compartment_set ? Report::Sections::invalid
                                                                        : Report::Sections::soma});
            parseOptional(valueIt,
                          "compartments",
                          report.compartments,
                          {report.type == Report::Type::compartment_set
                               ? Report::Compartments::invalid
                               : (report.sections == Report::Sections::soma
                                      ? Report::Compartments::center
                                      : Report::Compartments::all)});
            parseOptional(valueIt, "scaling", report.scaling, {Report::Scaling::area});

            parseOptional(valueIt, "unit", report.unit, {"mV"});
            parseMandatory(valueIt, "dt", debugStr, report.dt);
            parseMandatory(valueIt, "start_time", debugStr, report.startTime);
            parseMandatory(valueIt, "end_time", debugStr, report.endTime);
            parseOptional(valueIt, "file_name", report.fileName, {it.key() + ".h5"});
            parseOptional(valueIt, "enabled", report.enabled, {true});

            if (report.type == Report::Type::lfp) {
                if (valueIt.find("variable_name") != valueIt.end()) {
                    throw SonataError(
                        fmt::format("Field 'variable_name' is not allowed in {} (type 'lfp'). "
                                    "LFP reports always use the membrane current "
                                    "(i_membrane). Please remove 'variable_name' from the "
                                    "report configuration.",
                                    debugStr));
                }

                parseMandatory(valueIt, "electrodes_file", debugStr, report.electrodesFile);
                if (report.electrodesFile.empty()) {
                    throw SonataError(
                        fmt::format("'electrodes_file' must not be empty in {}", debugStr));
                }
                report.electrodesFile = toAbsolute(_basePath, report.electrodesFile);
                parseOptional(valueIt, "method", report.method, {Report::Method::by_cell});
            } else {
                parseMandatory(valueIt, "variable_name", debugStr, report.variableName);
                if (report.variableName.empty()) {
                    throw SonataError(
                        fmt::format("'variable_name' must not be empty in {}", debugStr));
                }
                // variable names can look like:
                // `v`, or `i_clamp`, or `Foo.bar` but not `..asdf`, or `asdf..`
                // or `asdf.asdf.asdf`
                const char* const varName = R"(\w+(?:\.?\w+)?)";
                // variable names are separated by `,` with any amount of whitespace separating
                // them
                const std::regex expr(fmt::format(R"({}(?:\s*,\s*{})*)", varName, varName));
                if (!std::regex_match(report.variableName, expr)) {
                    throw SonataError(fmt::format("Invalid comma separated variable names '{}'",
                                                  report.variableName));
                }

                if (valueIt.find("electrodes_file") != valueIt.end()) {
                    throw SonataError(
                        fmt::format("Field 'electrodes_file' is not allowed in {}. "
                                    "It is only valid for LFP reports.",
                                    debugStr));
                }
                if (valueIt.find("method") != valueIt.end()) {
                    throw SonataError(
                        fmt::format("Field 'method' is not allowed in {}. "
                                    "It is only valid for LFP reports.",
                                    debugStr));
                }
                report.method = Report::Method::by_cell;
            }

            const auto extension = fs::path(report.fileName).extension().string();
            if (extension.empty() || extension != ".h5") {
                report.fileName += ".h5";
            }
            report.fileName = toAbsolute(output.outputDir, report.fileName);
        }

        return result;
    }

    std::string parseNetwork() const {
        auto val = _json.value("network", "circuit_config.json");
        return toAbsolute(_basePath, val);
    }

    SimulatorType parseTargetSimulator() const {
        SimulatorType val = SimulatorType::NEURON;
        if (_json.contains("target_simulator")) {
            parseOptional(_json, "target_simulator", val, {SimulatorType::NEURON});
            return val;
        } else {
            try {
                const auto circuitFile = parseNetwork();
                const auto conf = CircuitConfig::fromFile(circuitFile);
                return conf.getTargetSimulator();
            } catch (...) {
                return SimulatorType::UNSPECIFIED;
            }
        }
        return val;
    }

    std::string parseNodeSetsFile() const noexcept {
        std::string val;
        if (_json.contains("node_sets_file")) {
            val = _json["node_sets_file"];
            return toAbsolute(_basePath, val);
        } else {
            try {
                const auto circuitFile = parseNetwork();
                const auto conf = CircuitConfig::fromFile(circuitFile);
                return conf.getNodeSetsPath();
            } catch (...) {
                // Don't throw CircuitConfig exceptions in SimulationConfig and return empty string
                return val;
            }
        }
    }

    std::string parseCompartmentSetsFile() const noexcept {
        std::string val;
        if (_json.contains("compartment_sets_file")) {
            val = _json["compartment_sets_file"];
            return toAbsolute(_basePath, val);
        }
        return val;
    }

    std::optional<std::string> parseNodeSet() const {
        if (_json.contains("node_set")) {
            return {_json["node_set"]};
        } else {
            return std::nullopt;
        }
    }

    InputMap parseInputs(double simDt) const {
        InputMap result;

        const auto inputsIt = _json.find("inputs");
        if (inputsIt == _json.end()) {
            return result;
        }

        for (auto it = inputsIt->begin(); it != inputsIt->end(); ++it) {
            const auto& valueIt = it.value();
            const auto debugStr = fmt::format("input {}", it.key());

            InputBase::Module module = InputBase::Module::invalid;
            parseMandatory(valueIt, "module", debugStr, module);

            const auto input = parseInputModule(valueIt, module, _basePath, debugStr, simDt);
            result.insert_or_assign(it.key(), input);

            auto mismatchingModuleInputType = [&it]() {
                const auto module_name = it->find("module")->get<std::string>();
                const auto input_type = it->find("input_type")->get<std::string>();
                throw SonataError(
                    fmt::format("An `input` has module `{}` and input_type `{}` which mismatch",
                                module_name,
                                input_type));
            };

            auto inputType = std::visit(
                [](const auto& v) -> InputBase::InputType {
                    using T = std::decay_t<decltype(v)>;
                    if constexpr (std::is_same_v<T, std::monostate>) {
                        return InputBase::InputType::invalid;
                    } else {
                        return v.inputType;
                    }
                },
                input);

            switch (inputType) {
            case InputBase::InputType::current_clamp: {
                if (!(std::holds_alternative<SimulationConfig::InputLinear>(input) ||
                      std::holds_alternative<SimulationConfig::InputRelativeLinear>(input) ||
                      std::holds_alternative<SimulationConfig::InputPulse>(input) ||
                      std::holds_alternative<SimulationConfig::InputSinusoidal>(input) ||
                      std::holds_alternative<SimulationConfig::InputSubthreshold>(input) ||
                      std::holds_alternative<SimulationConfig::InputNoise>(input) ||
                      std::holds_alternative<SimulationConfig::InputShotNoise>(input) ||
                      std::holds_alternative<SimulationConfig::InputRelativeShotNoise>(input) ||
                      std::holds_alternative<SimulationConfig::InputAbsoluteShotNoise>(input) ||
                      std::holds_alternative<SimulationConfig::InputHyperpolarizing>(input) ||
                      std::holds_alternative<SimulationConfig::InputOrnsteinUhlenbeck>(input) ||
                      std::holds_alternative<SimulationConfig::InputRelativeOrnsteinUhlenbeck>(
                          input) ||
                      std::holds_alternative<SimulationConfig::InputReplay>(input))) {
                    mismatchingModuleInputType();
                }
            } break;
            case InputBase::InputType::spikes:
                if (!(std::holds_alternative<SimulationConfig::InputSynapseReplay>(input) ||
                      std::holds_alternative<SimulationConfig::InputPoissonSpike>(input))) {
                    mismatchingModuleInputType();
                }
                break;
            case InputBase::InputType::voltage_clamp:
                if (!std::holds_alternative<SimulationConfig::InputSeclamp>(input)) {
                    mismatchingModuleInputType();
                }
                break;
            case InputBase::InputType::extracellular_stimulation:
                if (!std::holds_alternative<SimulationConfig::InputSpatiallyUniformEField>(input)) {
                    mismatchingModuleInputType();
                }
                break;
            case InputBase::InputType::conductance:
                if (!(std::holds_alternative<SimulationConfig::InputShotNoise>(input) ||
                      std::holds_alternative<SimulationConfig::InputRelativeShotNoise>(input) ||
                      std::holds_alternative<SimulationConfig::InputAbsoluteShotNoise>(input) ||
                      std::holds_alternative<SimulationConfig::InputOrnsteinUhlenbeck>(input) ||
                      std::holds_alternative<SimulationConfig::InputRelativeOrnsteinUhlenbeck>(
                          input))) {
                    mismatchingModuleInputType();
                }
                break;
            default:
                throw SonataError(fmt::format("Unknown input_type in {}", debugStr));
            }
        }
        return result;
    }

    std::vector<ConnectionOverride> parseConnectionOverrides() const {
        std::vector<ConnectionOverride> result;
        std::unordered_set<std::string> uniqueNames;

        const auto connIt = _json.find("connection_overrides");
        if (connIt == _json.end()) {
            return result;
        }

        if (!connIt->is_array()) {
            throw SonataError("`connection_overrides` must be an array");
        }

        result.reserve(connIt->size());

        for (auto it = connIt->begin(); it != connIt->end(); ++it) {
            const auto& valueIt = it.value();
            ConnectionOverride connect;
            parseMandatory(valueIt, "name", "connection_override", connect.name);
            if (!uniqueNames.insert(connect.name).second) {
                throw SonataError("Duplicate name '" + connect.name +
                                  "' in 'connection_overrides'");
            }
            const auto debugStr = fmt::format("connection_override {}", connect.name);
            parseMandatory(valueIt, "source", debugStr, connect.source);
            parseMandatory(valueIt, "target", debugStr, connect.target);
            parseOptional(valueIt, "weight", connect.weight);
            parseOptional(valueIt, "spont_minis", connect.spontMinis);
            parseOptional(valueIt, "synapse_configure", connect.synapseConfigure);
            parseOptional(valueIt, "modoverride", connect.modoverride);
            parseOptional(valueIt, "synapse_delay_override", connect.synapseDelayOverride);
            parseOptional(valueIt, "delay", connect.delay);
            parseOptional(valueIt, "neuromodulation_dtc", connect.neuromodulationDtc);
            parseOptional(valueIt, "neuromodulation_strength", connect.neuromodulationStrength);

            result.push_back(std::move(connect));
        }
        return result;
    }

    std::unordered_map<std::string, variantValueType> parseMetaData() const {
        std::unordered_map<std::string, variantValueType> result;
        const auto metaIt = _json.find("metadata");
        if (metaIt == _json.end()) {
            return result;
        }
        for (auto& it : metaIt->items()) {
            variantValueType res_val;
            parseVariantType(it.value(), res_val);
            result.insert({it.key(), res_val});
        }
        return result;
    }

    std::unordered_map<std::string, variantValueType> parseBetaFeatures() const {
        std::unordered_map<std::string, variantValueType> result;
        const auto fIt = _json.find("beta_features");
        if (fIt == _json.end()) {
            return result;
        }
        for (auto& it : fIt->items()) {
            variantValueType res_val;
            parseVariantType(it.value(), res_val);
            result.insert({it.key(), res_val});
        }
        return result;
    }

    std::string getExpandedJSON() const {
        return _json.dump();
    }

    std::vector<std::string> parseInputNames() const {
        const auto it = _orderedJson.find("inputs");
        if (it == _orderedJson.end()) {
            return {};
        }
        // No need to check for duplicate keys here: parseJSONRejectDuplicateKeys()
        // already throws on duplicates during construction, before this is called.
        std::vector<std::string> result;
        result.reserve(it->size());
        for (const auto& kv : it->items()) {
            result.push_back(kv.key());
        }
        return result;
    }

  private:
    const fs::path _basePath;
    const nlohmann::ordered_json _orderedJson;
    nlohmann::json _json;
};

SimulationConfig::SimulationConfig(const std::string& content, const std::string& basePath)
    : _basePath(fs::absolute(basePath).lexically_normal().string()) {
    const Parser parser(content, basePath);
    _expandedJSON = parser.getExpandedJSON();
    _run = parser.parseRun();
    _output = parser.parseOutput();
    _conditions = parser.parseConditions();
    _reports = parser.parseReports(_output);
    _network = parser.parseNetwork();
    _inputs = parser.parseInputs(_run.dt);
    _inputNames = parser.parseInputNames();
    _connection_overrides = parser.parseConnectionOverrides();
    _targetSimulator = parser.parseTargetSimulator();
    _nodeSetsFile = parser.parseNodeSetsFile();
    _compartmentSetsFile = parser.parseCompartmentSetsFile();
    _nodeSet = parser.parseNodeSet();
    _metaData = parser.parseMetaData();
    _betaFeatures = parser.parseBetaFeatures();
}

SimulationConfig SimulationConfig::fromFile(const std::string& path) {
    return {readFile(path), fs::absolute(fs::path(path)).parent_path()};
}

const std::string& SimulationConfig::getBasePath() const noexcept {
    return _basePath;
}

const SimulationConfig::Run& SimulationConfig::getRun() const noexcept {
    return _run;
}

const SimulationConfig::Output& SimulationConfig::getOutput() const noexcept {
    return _output;
}

const SimulationConfig::Conditions& SimulationConfig::getConditions() const noexcept {
    return _conditions;
}

const std::vector<SimulationConfig::Modification>& SimulationConfig::Conditions::getModifications()
    const noexcept {
    return modifications;
}

const std::string& SimulationConfig::getNetwork() const noexcept {
    return _network;
}

std::set<std::string> SimulationConfig::listReportNames() const {
    return getMapKeys(_reports);
}

const SimulationConfig::Report& SimulationConfig::getReport(const std::string& name) const {
    const auto it = _reports.find(name);
    if (it == _reports.end()) {
        throw SonataError(
            fmt::format("The report '{}' is not present in the simulation config file", name));
    }

    return it->second;
}

const std::vector<std::string>& SimulationConfig::listInputNames() const noexcept {
    return _inputNames;
}

const SimulationConfig::Input& SimulationConfig::getInput(const std::string& name) const {
    const auto it = _inputs.find(name);
    if (it == _inputs.end()) {
        throw SonataError(
            fmt::format("The input '{}' is not present in the simulation config file", name));
    }
    return it->second;
}

const std::vector<SimulationConfig::ConnectionOverride>& SimulationConfig::getConnectionOverrides()
    const noexcept {
    return _connection_overrides;
}

const SimulatorType& SimulationConfig::getTargetSimulator() const {
    return _targetSimulator;
}

const std::string& SimulationConfig::getNodeSetsFile() const noexcept {
    return _nodeSetsFile;
}

const std::string& SimulationConfig::getCompartmentSetsFile() const noexcept {
    return _compartmentSetsFile;
}

const std::optional<std::string>& SimulationConfig::getNodeSet() const noexcept {
    return _nodeSet;
}

const std::unordered_map<std::string, variantValueType>& SimulationConfig::getMetaData()
    const noexcept {
    return _metaData;
}

const std::unordered_map<std::string, variantValueType>& SimulationConfig::getBetaFeatures()
    const noexcept {
    return _betaFeatures;
}

const std::string& SimulationConfig::getExpandedJSON() const {
    return _expandedJSON;
}

}  // namespace sonata
}  // namespace bbp
