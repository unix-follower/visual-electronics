#include <filesystem>
#include <stdexcept>
#include <array>
#include <cstring>

#include <gtest/gtest.h>

#include "visual_electronics_vulkan/analog_parity.hpp"
#include "visual_electronics_vulkan/battery_management_parity.hpp"
#include "visual_electronics_vulkan/control_systems_parity.hpp"
#include "visual_electronics_vulkan/interaction_controls.hpp"
#include "visual_electronics_vulkan/interaction_state.hpp"
#include "visual_electronics_vulkan/mixed_signal_parity.hpp"
#include "visual_electronics_vulkan/optoelectronics_photonics_parity.hpp"
#include "visual_electronics_vulkan/pcb_design_parity.hpp"
#include "visual_electronics_vulkan/power_electronics_parity.hpp"
#include "visual_electronics_vulkan/power_electronics_parity.hpp"
#include "visual_electronics_vulkan/rf_microwave_parity.hpp"
#include "visual_electronics_vulkan/semiconductor_microelectronics_parity.hpp"
#include "visual_electronics_vulkan/scene_mesh.hpp"
#include "visual_electronics_vulkan/scene_pipeline.hpp"
#include "visual_electronics_vulkan/scene_program.hpp"
#include "visual_electronics_vulkan/scene_upload.hpp"
#include "visual_electronics_vulkan/vulkan_bootstrap.hpp"

namespace {

using visual_electronics_vulkan::IndexedAnalogParityPack;

std::filesystem::path parity_pack_path() {
	return std::filesystem::path(PHASE2_PARITY_PACK_PATH);
}

std::filesystem::path mixed_signal_parity_pack_path() {
	return std::filesystem::path(PHASE6_PARITY_PACK_PATH);
}

std::filesystem::path rf_parity_pack_path() {
	return std::filesystem::path(PHASE8_PARITY_PACK_PATH);
}

std::filesystem::path power_parity_pack_path() {
	return std::filesystem::path(PHASE10_PARITY_PACK_PATH);
}

std::filesystem::path battery_parity_pack_path() {
	return std::filesystem::path(PHASE12_PARITY_PACK_PATH);
}

std::filesystem::path control_parity_pack_path() {
	return std::filesystem::path(PHASE14_PARITY_PACK_PATH);
}

std::filesystem::path semiconductor_parity_pack_path() {
	return std::filesystem::path(PHASE16_PARITY_PACK_PATH);
}

std::filesystem::path optoelectronics_parity_pack_path() {
	return std::filesystem::path(PHASE18_PARITY_PACK_PATH);
}

std::filesystem::path pcb_design_parity_pack_path() {
	return std::filesystem::path(PHASE20_PARITY_PACK_PATH);
}

}  // namespace

TEST(pcb_design_parity_pack, loads_phase_19_contract_from_json) {
	const auto parityPack = visual_electronics_vulkan::loadPcbDesignParityPack(pcb_design_parity_pack_path());

	EXPECT_EQ(parityPack.formatVersion, "phase-19-pcb-design-v1");
	EXPECT_EQ(parityPack.domain, "pcb-design");
	EXPECT_EQ(parityPack.generatedAt, "2026-06-06T00:00:00.000Z");
	EXPECT_EQ(parityPack.presets.size(), 4U);
	EXPECT_EQ(parityPack.fixtures.size(), 4U);
}

TEST(pcb_design_parity_pack, serializes_and_parses_phase_19_contract_roundtrip) {
	const auto parityPack = visual_electronics_vulkan::loadPcbDesignParityPack(pcb_design_parity_pack_path());
	const auto serializedParityPack = visual_electronics_vulkan::serializePcbDesignParityPack(parityPack);
	const auto reparsedParityPack = visual_electronics_vulkan::parsePcbDesignParityPack(serializedParityPack);

	EXPECT_EQ(reparsedParityPack.formatVersion, parityPack.formatVersion);
	EXPECT_EQ(reparsedParityPack.domain, parityPack.domain);
	EXPECT_EQ(reparsedParityPack.generatedAt, parityPack.generatedAt);
	ASSERT_EQ(reparsedParityPack.presets.size(), parityPack.presets.size());
	ASSERT_EQ(reparsedParityPack.fixtures.size(), parityPack.fixtures.size());
	EXPECT_EQ(reparsedParityPack.presets[0].id, parityPack.presets[0].id);
	EXPECT_EQ(reparsedParityPack.presets[0].waveform.signalOrder.size(), parityPack.presets[0].waveform.signalOrder.size());
	EXPECT_EQ(reparsedParityPack.fixtures[0].waveformCheckpoints[0].expectedSignals.size(), parityPack.fixtures[0].waveformCheckpoints[0].expectedSignals.size());
}

TEST(pcb_design_parity_pack, indexes_presets_and_fixtures_by_id) {
	auto indexedParityPack = visual_electronics_vulkan::indexPcbDesignParityPack(
		visual_electronics_vulkan::loadPcbDesignParityPack(pcb_design_parity_pack_path())
	);

	ASSERT_TRUE(indexedParityPack.presetsById.contains("differential-pair-impedance"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("decoupling-return-path"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("thermal-via-spreading"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("emi-crosstalk-guarding"));
	ASSERT_TRUE(indexedParityPack.fixturesByPresetId.contains("emi-crosstalk-guarding"));

	EXPECT_EQ(indexedParityPack.fixturesByPresetId.at("differential-pair-impedance")->waveformSampleCount, 9);
	EXPECT_DOUBLE_EQ(indexedParityPack.fixturesByPresetId.at("thermal-via-spreading")->waveformDurationMs, 6000);
	EXPECT_EQ(indexedParityPack.presetsById.at("decoupling-return-path")->waveform.signalOrder[0], "loopInductance");
}

TEST(pcb_design_parity_pack, rejects_fixture_referencing_unknown_preset) {
	const std::string invalidParityPack = R"json({
		"formatVersion": "phase-19-pcb-design-v1",
		"domain": "pcb-design",
		"generatedAt": "2026-06-06T00:00:00.000Z",
		"presets": [
			{
				"id": "differential-pair-impedance",
				"title": "Differential Pair Impedance",
				"summary": "Preset.",
				"usageFrequency": "daily",
				"analysisFocus": "signal-integrity",
				"components": [],
				"scene": [],
				"learningGoals": [],
				"waveform": { "type": "differential-pair", "signalOrder": ["impedance"], "sampleRateHz": 18 }
			}
		],
		"fixtures": [
			{
				"presetId": "missing-preset",
				"waveformDurationMs": 6000,
				"waveformSampleCount": 9,
				"expectedMetrics": [
					{ "label": "Differential Impedance", "value": 1, "unit": "Ohm" }
				],
				"waveformCheckpoints": [
					{ "sampleIndex": 0, "expectedSignals": { "impedance": 1.0 } }
				]
			}
		]
	})json";

	EXPECT_THROW(
		{
			const auto parityPack = visual_electronics_vulkan::parsePcbDesignParityPack(invalidParityPack);
			(void)visual_electronics_vulkan::indexPcbDesignParityPack(parityPack);
		},
		std::invalid_argument
	);
}

TEST(pcb_design_parity_pack, matches_metric_fixtures_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexPcbDesignParityPack(
		visual_electronics_vulkan::loadPcbDesignParityPack(pcb_design_parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto metrics = visual_electronics_vulkan::calculatePcbDesignMetrics(*presetIterator->second);
		ASSERT_EQ(metrics.size(), fixture->expectedMetrics.size());

		for (std::size_t index = 0; index < metrics.size(); ++index) {
			EXPECT_EQ(metrics[index].label, fixture->expectedMetrics[index].label);
			EXPECT_EQ(metrics[index].unit, fixture->expectedMetrics[index].unit);
			EXPECT_NEAR(metrics[index].value, fixture->expectedMetrics[index].value, 1e-6);
		}
	}
}

TEST(pcb_design_parity_pack, matches_waveform_checkpoints_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexPcbDesignParityPack(
		visual_electronics_vulkan::loadPcbDesignParityPack(pcb_design_parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto samples = visual_electronics_vulkan::generatePcbDesignWaveformSamples(
			*presetIterator->second,
			fixture->waveformDurationMs,
			static_cast<std::size_t>(fixture->waveformSampleCount)
		);

		ASSERT_EQ(samples.size(), static_cast<std::size_t>(fixture->waveformSampleCount));

		for (const auto& checkpoint : fixture->waveformCheckpoints) {
			ASSERT_LT(static_cast<std::size_t>(checkpoint.sampleIndex), samples.size());
			for (const auto& [signalId, expectedValue] : checkpoint.expectedSignals) {
				ASSERT_TRUE(samples[static_cast<std::size_t>(checkpoint.sampleIndex)].signals.contains(signalId));
				EXPECT_NEAR(
					samples[static_cast<std::size_t>(checkpoint.sampleIndex)].signals.at(signalId),
					expectedValue,
					1e-3
				) << presetId << ":" << signalId;
			}
		}
	}
}

TEST(pcb_design_parity_pack, applies_component_overrides_and_updates_scene_labels) {
	const auto indexedParityPack = visual_electronics_vulkan::indexPcbDesignParityPack(
		visual_electronics_vulkan::loadPcbDesignParityPack(pcb_design_parity_pack_path())
	);
	const auto* preset = indexedParityPack.presetsById.at("differential-pair-impedance");
	const auto workingBoard = visual_electronics_vulkan::buildWorkingBoard(
		*preset,
		{{"traceWidth", 0.22}, {"routeLength", 52.0}}
	);

	const auto traceWidthIterator = std::find_if(
		workingBoard.components.begin(),
		workingBoard.components.end(),
		[](const visual_electronics_vulkan::PcbDesignComponentSpec& component) {
			return component.id == "traceWidth";
		}
	);
	const auto routeLengthIterator = std::find_if(
		workingBoard.components.begin(),
		workingBoard.components.end(),
		[](const visual_electronics_vulkan::PcbDesignComponentSpec& component) {
			return component.id == "routeLength";
		}
	);
	const auto traceWidthLabelIterator = std::find_if(
		workingBoard.scene.begin(),
		workingBoard.scene.end(),
		[](const visual_electronics_vulkan::PcbDesignScenePrimitive& primitive) {
			return primitive.componentId == "traceWidth";
		}
	);
	const auto routeLengthLabelIterator = std::find_if(
		workingBoard.scene.begin(),
		workingBoard.scene.end(),
		[](const visual_electronics_vulkan::PcbDesignScenePrimitive& primitive) {
			return primitive.componentId == "routeLength";
		}
	);

	ASSERT_NE(traceWidthIterator, workingBoard.components.end());
	ASSERT_NE(routeLengthIterator, workingBoard.components.end());
	ASSERT_NE(traceWidthLabelIterator, workingBoard.scene.end());
	ASSERT_NE(routeLengthLabelIterator, workingBoard.scene.end());

	EXPECT_DOUBLE_EQ(traceWidthIterator->value, 0.22);
	EXPECT_DOUBLE_EQ(routeLengthIterator->value, 52.0);
	EXPECT_EQ(traceWidthLabelIterator->label, "Trace width 0.22 mm");
	EXPECT_EQ(routeLengthLabelIterator->label, "Route length 52.0 mm");
}

TEST(control_systems_parity_pack, loads_phase_13_contract_from_json) {
	const auto parityPack = visual_electronics_vulkan::loadControlSystemsParityPack(control_parity_pack_path());

	EXPECT_EQ(parityPack.formatVersion, "phase-13-control-systems-v1");
	EXPECT_EQ(parityPack.domain, "control-systems");
	EXPECT_EQ(parityPack.generatedAt, "2026-06-06T00:00:00.000Z");
	EXPECT_EQ(parityPack.presets.size(), 4U);
	EXPECT_EQ(parityPack.fixtures.size(), 4U);
}

TEST(control_systems_parity_pack, serializes_and_parses_phase_13_contract_roundtrip) {
	const auto parityPack = visual_electronics_vulkan::loadControlSystemsParityPack(control_parity_pack_path());
	const auto serializedParityPack = visual_electronics_vulkan::serializeControlSystemsParityPack(parityPack);
	const auto reparsedParityPack = visual_electronics_vulkan::parseControlSystemsParityPack(serializedParityPack);

	EXPECT_EQ(reparsedParityPack.formatVersion, parityPack.formatVersion);
	EXPECT_EQ(reparsedParityPack.domain, parityPack.domain);
	EXPECT_EQ(reparsedParityPack.generatedAt, parityPack.generatedAt);
	ASSERT_EQ(reparsedParityPack.presets.size(), parityPack.presets.size());
	ASSERT_EQ(reparsedParityPack.fixtures.size(), parityPack.fixtures.size());
	EXPECT_EQ(reparsedParityPack.presets[0].id, parityPack.presets[0].id);
	EXPECT_EQ(reparsedParityPack.presets[0].waveform.signalOrder.size(), parityPack.presets[0].waveform.signalOrder.size());
	EXPECT_EQ(reparsedParityPack.fixtures[0].waveformCheckpoints[0].expectedSignals.size(), parityPack.fixtures[0].waveformCheckpoints[0].expectedSignals.size());
}

TEST(control_systems_parity_pack, indexes_presets_and_fixtures_by_id) {
	auto indexedParityPack = visual_electronics_vulkan::indexControlSystemsParityPack(
		visual_electronics_vulkan::loadControlSystemsParityPack(control_parity_pack_path())
	);

	ASSERT_TRUE(indexedParityPack.presetsById.contains("pi-speed-tracking"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("pid-position-servo"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("load-disturbance-rejection"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("saturation-limited-servo"));
	ASSERT_TRUE(indexedParityPack.fixturesByPresetId.contains("saturation-limited-servo"));

	EXPECT_EQ(indexedParityPack.fixturesByPresetId.at("pi-speed-tracking")->waveformSampleCount, 9);
	EXPECT_DOUBLE_EQ(indexedParityPack.fixturesByPresetId.at("load-disturbance-rejection")->waveformDurationMs, 6000);
	EXPECT_EQ(indexedParityPack.presetsById.at("pid-position-servo")->waveform.signalOrder[0], "setpoint");
}

TEST(control_systems_parity_pack, rejects_fixture_referencing_unknown_preset) {
	const std::string invalidParityPack = R"json({
		"formatVersion": "phase-13-control-systems-v1",
		"domain": "control-systems",
		"generatedAt": "2026-06-06T00:00:00.000Z",
		"presets": [
			{
				"id": "pi-speed-tracking",
				"title": "PI Speed Tracking",
				"summary": "Tracking preset.",
				"usageFrequency": "daily",
				"analysisFocus": "tracking",
				"components": [],
				"scene": [],
				"learningGoals": [],
				"waveform": { "type": "pi-tracking", "signalOrder": ["setpoint"], "sampleRateHz": 24 }
			}
		],
		"fixtures": [
			{
				"presetId": "missing-preset",
				"waveformDurationMs": 6000,
				"waveformSampleCount": 9,
				"expectedMetrics": [
					{ "label": "Rise Time", "value": 1, "unit": "ms" }
				],
				"waveformCheckpoints": [
					{ "sampleIndex": 0, "expectedSignals": { "setpoint": 1.0 } }
				]
			}
		]
	})json";

	EXPECT_THROW(
		{
			const auto parityPack = visual_electronics_vulkan::parseControlSystemsParityPack(invalidParityPack);
			(void)visual_electronics_vulkan::indexControlSystemsParityPack(parityPack);
		},
		std::invalid_argument
	);
}

TEST(control_systems_parity_pack, matches_metric_fixtures_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexControlSystemsParityPack(
		visual_electronics_vulkan::loadControlSystemsParityPack(control_parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto metrics = visual_electronics_vulkan::calculateMetrics(*presetIterator->second);
		ASSERT_EQ(metrics.size(), fixture->expectedMetrics.size());

		for (std::size_t index = 0; index < metrics.size(); ++index) {
			EXPECT_EQ(metrics[index].label, fixture->expectedMetrics[index].label);
			EXPECT_EQ(metrics[index].unit, fixture->expectedMetrics[index].unit);
			EXPECT_NEAR(metrics[index].value, fixture->expectedMetrics[index].value, 1e-6);
		}
	}
}

TEST(control_systems_parity_pack, matches_waveform_checkpoints_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexControlSystemsParityPack(
		visual_electronics_vulkan::loadControlSystemsParityPack(control_parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto samples = visual_electronics_vulkan::generateWaveformSamples(
			*presetIterator->second,
			fixture->waveformDurationMs,
			static_cast<std::size_t>(fixture->waveformSampleCount)
		);

		ASSERT_EQ(samples.size(), static_cast<std::size_t>(fixture->waveformSampleCount));

		for (const auto& checkpoint : fixture->waveformCheckpoints) {
			ASSERT_LT(static_cast<std::size_t>(checkpoint.sampleIndex), samples.size());
			for (const auto& [signalId, expectedValue] : checkpoint.expectedSignals) {
				ASSERT_TRUE(samples[static_cast<std::size_t>(checkpoint.sampleIndex)].signals.contains(signalId));
				EXPECT_NEAR(
					samples[static_cast<std::size_t>(checkpoint.sampleIndex)].signals.at(signalId),
					expectedValue,
					1e-3
				) << presetId << ":" << signalId;
			}
		}
	}
}

TEST(control_systems_parity_pack, applies_component_overrides_and_updates_scene_labels) {
	const auto indexedParityPack = visual_electronics_vulkan::indexControlSystemsParityPack(
		visual_electronics_vulkan::loadControlSystemsParityPack(control_parity_pack_path())
	);
	const auto* preset = indexedParityPack.presetsById.at("pi-speed-tracking");
	const auto workingCircuit = visual_electronics_vulkan::buildWorkingCircuit(
		*preset,
		{{"kp", 2.1}, {"plantTau", 1.2}, {"limit", 1.6}}
	);

	const auto kpIterator = std::find_if(
		workingCircuit.components.begin(),
		workingCircuit.components.end(),
		[](const visual_electronics_vulkan::ControlComponentSpec& component) {
			return component.id == "kp";
		}
	);
	const auto plantTauIterator = std::find_if(
		workingCircuit.components.begin(),
		workingCircuit.components.end(),
		[](const visual_electronics_vulkan::ControlComponentSpec& component) {
			return component.id == "plantTau";
		}
	);
	const auto kpLabelIterator = std::find_if(
		workingCircuit.scene.begin(),
		workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::ControlScenePrimitive& primitive) {
			return primitive.componentId == "kp";
		}
	);
	const auto plantTauLabelIterator = std::find_if(
		workingCircuit.scene.begin(),
		workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::ControlScenePrimitive& primitive) {
			return primitive.componentId == "plantTau";
		}
	);

	ASSERT_NE(kpIterator, workingCircuit.components.end());
	ASSERT_NE(plantTauIterator, workingCircuit.components.end());
	ASSERT_NE(kpLabelIterator, workingCircuit.scene.end());
	ASSERT_NE(plantTauLabelIterator, workingCircuit.scene.end());

	EXPECT_DOUBLE_EQ(kpIterator->value, 2.1);
	EXPECT_DOUBLE_EQ(plantTauIterator->value, 1.2);
	EXPECT_EQ(kpLabelIterator->label, "Kp 2.10");
	EXPECT_EQ(plantTauLabelIterator->label, "Plant tau 1.20 s");
}

TEST(semiconductor_microelectronics_parity_pack, loads_phase_15_contract_from_json) {
	const auto parityPack = visual_electronics_vulkan::loadSemiconductorMicroelectronicsParityPack(
		semiconductor_parity_pack_path()
	);

	EXPECT_EQ(parityPack.formatVersion, "phase-15-semiconductor-microelectronics-v1");
	EXPECT_EQ(parityPack.domain, "semiconductor-microelectronics");
	EXPECT_EQ(parityPack.generatedAt, "2026-06-06T00:00:00.000Z");
	EXPECT_EQ(parityPack.presets.size(), 4U);
	EXPECT_EQ(parityPack.fixtures.size(), 4U);
}

TEST(semiconductor_microelectronics_parity_pack, serializes_and_parses_phase_15_contract_roundtrip) {
	const auto parityPack = visual_electronics_vulkan::loadSemiconductorMicroelectronicsParityPack(
		semiconductor_parity_pack_path()
	);
	const auto serializedParityPack = visual_electronics_vulkan::serializeSemiconductorMicroelectronicsParityPack(parityPack);
	const auto reparsedParityPack = visual_electronics_vulkan::parseSemiconductorMicroelectronicsParityPack(serializedParityPack);

	EXPECT_EQ(reparsedParityPack.formatVersion, parityPack.formatVersion);
	EXPECT_EQ(reparsedParityPack.domain, parityPack.domain);
	EXPECT_EQ(reparsedParityPack.generatedAt, parityPack.generatedAt);
	ASSERT_EQ(reparsedParityPack.presets.size(), parityPack.presets.size());
	ASSERT_EQ(reparsedParityPack.fixtures.size(), parityPack.fixtures.size());
	EXPECT_EQ(reparsedParityPack.presets[0].id, parityPack.presets[0].id);
	EXPECT_EQ(reparsedParityPack.presets[0].waveform.signalOrder.size(), parityPack.presets[0].waveform.signalOrder.size());
	EXPECT_EQ(
		reparsedParityPack.fixtures[0].waveformCheckpoints[0].expectedSignals.size(),
		parityPack.fixtures[0].waveformCheckpoints[0].expectedSignals.size()
	);
}

TEST(semiconductor_microelectronics_parity_pack, indexes_presets_and_fixtures_by_id) {
	auto indexedParityPack = visual_electronics_vulkan::indexSemiconductorMicroelectronicsParityPack(
		visual_electronics_vulkan::loadSemiconductorMicroelectronicsParityPack(semiconductor_parity_pack_path())
	);

	ASSERT_TRUE(indexedParityPack.presetsById.contains("silicon-diode-forward-bias"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("bjt-bias-network"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("mosfet-gate-drive-cell"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("common-emitter-amplifier"));
	ASSERT_TRUE(indexedParityPack.fixturesByPresetId.contains("common-emitter-amplifier"));

	EXPECT_EQ(indexedParityPack.fixturesByPresetId.at("silicon-diode-forward-bias")->waveformSampleCount, 9);
	EXPECT_DOUBLE_EQ(indexedParityPack.fixturesByPresetId.at("common-emitter-amplifier")->waveformDurationMs, 6000);
	EXPECT_EQ(indexedParityPack.presetsById.at("mosfet-gate-drive-cell")->waveform.signalOrder[0], "gate");
}

TEST(semiconductor_microelectronics_parity_pack, rejects_fixture_referencing_unknown_preset) {
	const std::string invalidParityPack = R"json({
		"formatVersion": "phase-15-semiconductor-microelectronics-v1",
		"domain": "semiconductor-microelectronics",
		"generatedAt": "2026-06-06T00:00:00.000Z",
		"presets": [
			{
				"id": "silicon-diode-forward-bias",
				"title": "Silicon Diode Forward Bias",
				"summary": "Tracking preset.",
				"usageFrequency": "daily",
				"analysisFocus": "device-curves",
				"components": [],
				"scene": [],
				"learningGoals": [],
				"waveform": { "type": "diode-curve", "signalOrder": ["voltage"], "sampleRateHz": 18 }
			}
		],
		"fixtures": [
			{
				"presetId": "missing-preset",
				"waveformDurationMs": 6000,
				"waveformSampleCount": 9,
				"expectedMetrics": [
					{ "label": "Forward Current", "value": 1, "unit": "mA" }
				],
				"waveformCheckpoints": [
					{ "sampleIndex": 0, "expectedSignals": { "voltage": 0.0 } }
				]
			}
		]
	})json";

	EXPECT_THROW(
		{
			const auto parityPack = visual_electronics_vulkan::parseSemiconductorMicroelectronicsParityPack(invalidParityPack);
			(void)visual_electronics_vulkan::indexSemiconductorMicroelectronicsParityPack(parityPack);
		},
		std::invalid_argument
	);
}

TEST(semiconductor_microelectronics_parity_pack, matches_metric_fixtures_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexSemiconductorMicroelectronicsParityPack(
		visual_electronics_vulkan::loadSemiconductorMicroelectronicsParityPack(semiconductor_parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto metrics = visual_electronics_vulkan::calculateMetrics(*presetIterator->second);
		ASSERT_EQ(metrics.size(), fixture->expectedMetrics.size());

		for (std::size_t index = 0; index < metrics.size(); ++index) {
			EXPECT_EQ(metrics[index].label, fixture->expectedMetrics[index].label);
			EXPECT_EQ(metrics[index].unit, fixture->expectedMetrics[index].unit);
			EXPECT_NEAR(metrics[index].value, fixture->expectedMetrics[index].value, 1e-6);
		}
	}
}

TEST(semiconductor_microelectronics_parity_pack, matches_waveform_checkpoints_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexSemiconductorMicroelectronicsParityPack(
		visual_electronics_vulkan::loadSemiconductorMicroelectronicsParityPack(semiconductor_parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto samples = visual_electronics_vulkan::generateWaveformSamples(
			*presetIterator->second,
			fixture->waveformDurationMs,
			static_cast<std::size_t>(fixture->waveformSampleCount)
		);

		ASSERT_EQ(samples.size(), static_cast<std::size_t>(fixture->waveformSampleCount));

		for (const auto& checkpoint : fixture->waveformCheckpoints) {
			ASSERT_LT(static_cast<std::size_t>(checkpoint.sampleIndex), samples.size());
			for (const auto& [signalId, expectedValue] : checkpoint.expectedSignals) {
				ASSERT_TRUE(samples[static_cast<std::size_t>(checkpoint.sampleIndex)].signals.contains(signalId));
				EXPECT_NEAR(
					samples[static_cast<std::size_t>(checkpoint.sampleIndex)].signals.at(signalId),
					expectedValue,
					1e-3
				) << presetId << ":" << signalId;
			}
		}
	}
}

TEST(semiconductor_microelectronics_parity_pack, applies_component_overrides_and_updates_scene_labels) {
	const auto indexedParityPack = visual_electronics_vulkan::indexSemiconductorMicroelectronicsParityPack(
		visual_electronics_vulkan::loadSemiconductorMicroelectronicsParityPack(semiconductor_parity_pack_path())
	);
	const auto* preset = indexedParityPack.presetsById.at("silicon-diode-forward-bias");
	const auto workingCircuit = visual_electronics_vulkan::buildWorkingCircuit(
		*preset,
		{{"sourceVoltage", 1.05}, {"thermalSlope", 28.0}}
	);

	const auto sourceIterator = std::find_if(
		workingCircuit.components.begin(),
		workingCircuit.components.end(),
		[](const visual_electronics_vulkan::SemiconductorComponentSpec& component) {
			return component.id == "sourceVoltage";
		}
	);
	const auto thermalIterator = std::find_if(
		workingCircuit.components.begin(),
		workingCircuit.components.end(),
		[](const visual_electronics_vulkan::SemiconductorComponentSpec& component) {
			return component.id == "thermalSlope";
		}
	);
	const auto sourceLabelIterator = std::find_if(
		workingCircuit.scene.begin(),
		workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::SemiconductorScenePrimitive& primitive) {
			return primitive.componentId == "sourceVoltage";
		}
	);
	const auto thermalLabelIterator = std::find_if(
		workingCircuit.scene.begin(),
		workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::SemiconductorScenePrimitive& primitive) {
			return primitive.componentId == "thermalSlope";
		}
	);

	ASSERT_NE(sourceIterator, workingCircuit.components.end());
	ASSERT_NE(thermalIterator, workingCircuit.components.end());
	ASSERT_NE(sourceLabelIterator, workingCircuit.scene.end());
	ASSERT_NE(thermalLabelIterator, workingCircuit.scene.end());

	EXPECT_DOUBLE_EQ(sourceIterator->value, 1.05);
	EXPECT_DOUBLE_EQ(thermalIterator->value, 28.0);
	EXPECT_EQ(sourceLabelIterator->label, "Source 1.05 V");
	EXPECT_EQ(thermalLabelIterator->label, "Thermal slope 28.0 mV");
}

TEST(optoelectronics_photonics_parity_pack, loads_phase_17_contract_from_json) {
	const auto parityPack = visual_electronics_vulkan::loadOptoelectronicsPhotonicsParityPack(
		optoelectronics_parity_pack_path()
	);

	EXPECT_EQ(parityPack.formatVersion, "phase-17-optoelectronics-photonics-v1");
	EXPECT_EQ(parityPack.domain, "optoelectronics-photonics");
	EXPECT_EQ(parityPack.generatedAt, "2026-06-06T00:00:00.000Z");
	EXPECT_EQ(parityPack.presets.size(), 4U);
	EXPECT_EQ(parityPack.fixtures.size(), 4U);
}

TEST(optoelectronics_photonics_parity_pack, serializes_and_parses_phase_17_contract_roundtrip) {
	const auto parityPack = visual_electronics_vulkan::loadOptoelectronicsPhotonicsParityPack(
		optoelectronics_parity_pack_path()
	);
	const auto serializedParityPack = visual_electronics_vulkan::serializeOptoelectronicsPhotonicsParityPack(parityPack);
	const auto reparsedParityPack = visual_electronics_vulkan::parseOptoelectronicsPhotonicsParityPack(serializedParityPack);

	EXPECT_EQ(reparsedParityPack.formatVersion, parityPack.formatVersion);
	EXPECT_EQ(reparsedParityPack.domain, parityPack.domain);
	EXPECT_EQ(reparsedParityPack.generatedAt, parityPack.generatedAt);
	ASSERT_EQ(reparsedParityPack.presets.size(), parityPack.presets.size());
	ASSERT_EQ(reparsedParityPack.fixtures.size(), parityPack.fixtures.size());
	EXPECT_EQ(reparsedParityPack.presets[0].id, parityPack.presets[0].id);
	EXPECT_EQ(reparsedParityPack.presets[0].waveform.signalOrder.size(), parityPack.presets[0].waveform.signalOrder.size());
	EXPECT_EQ(
		reparsedParityPack.fixtures[0].waveformCheckpoints[0].expectedSignals.size(),
		parityPack.fixtures[0].waveformCheckpoints[0].expectedSignals.size()
	);
}

TEST(optoelectronics_photonics_parity_pack, indexes_presets_and_fixtures_by_id) {
	auto indexedParityPack = visual_electronics_vulkan::indexOptoelectronicsPhotonicsParityPack(
		visual_electronics_vulkan::loadOptoelectronicsPhotonicsParityPack(optoelectronics_parity_pack_path())
	);

	ASSERT_TRUE(indexedParityPack.presetsById.contains("led-forward-efficiency"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("photodiode-tia-sensing"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("laser-diode-driver-margin"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("optical-link-attenuation"));
	ASSERT_TRUE(indexedParityPack.fixturesByPresetId.contains("optical-link-attenuation"));

	EXPECT_EQ(indexedParityPack.fixturesByPresetId.at("led-forward-efficiency")->waveformSampleCount, 9);
	EXPECT_DOUBLE_EQ(indexedParityPack.fixturesByPresetId.at("optical-link-attenuation")->waveformDurationMs, 6000);
	EXPECT_EQ(indexedParityPack.presetsById.at("laser-diode-driver-margin")->waveform.signalOrder[0], "biasCurrent");
}

TEST(optoelectronics_photonics_parity_pack, rejects_fixture_referencing_unknown_preset) {
	const std::string invalidParityPack = R"json({
		"formatVersion": "phase-17-optoelectronics-photonics-v1",
		"domain": "optoelectronics-photonics",
		"generatedAt": "2026-06-06T00:00:00.000Z",
		"presets": [
			{
				"id": "led-forward-efficiency",
				"title": "LED Forward Efficiency",
				"summary": "Tracking preset.",
				"usageFrequency": "daily",
				"analysisFocus": "emitters",
				"components": [],
				"scene": [],
				"learningGoals": [],
				"waveform": { "type": "led-output", "signalOrder": ["current"], "sampleRateHz": 18 }
			}
		],
		"fixtures": [
			{
				"presetId": "missing-preset",
				"waveformDurationMs": 6000,
				"waveformSampleCount": 9,
				"expectedMetrics": [
					{ "label": "Optical Output", "value": 1, "unit": "mW" }
				],
				"waveformCheckpoints": [
					{ "sampleIndex": 0, "expectedSignals": { "current": 1.0 } }
				]
			}
		]
	})json";

	EXPECT_THROW(
		{
			const auto parityPack = visual_electronics_vulkan::parseOptoelectronicsPhotonicsParityPack(invalidParityPack);
			(void)visual_electronics_vulkan::indexOptoelectronicsPhotonicsParityPack(parityPack);
		},
		std::invalid_argument
	);
}

TEST(optoelectronics_photonics_parity_pack, matches_metric_fixtures_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexOptoelectronicsPhotonicsParityPack(
		visual_electronics_vulkan::loadOptoelectronicsPhotonicsParityPack(optoelectronics_parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto metrics = visual_electronics_vulkan::calculateMetrics(*presetIterator->second);
		ASSERT_EQ(metrics.size(), fixture->expectedMetrics.size());

		for (std::size_t index = 0; index < metrics.size(); ++index) {
			EXPECT_EQ(metrics[index].label, fixture->expectedMetrics[index].label);
			EXPECT_EQ(metrics[index].unit, fixture->expectedMetrics[index].unit);
			EXPECT_NEAR(metrics[index].value, fixture->expectedMetrics[index].value, 1e-6);
		}
	}
}

TEST(optoelectronics_photonics_parity_pack, matches_waveform_checkpoints_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexOptoelectronicsPhotonicsParityPack(
		visual_electronics_vulkan::loadOptoelectronicsPhotonicsParityPack(optoelectronics_parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto samples = visual_electronics_vulkan::generateWaveformSamples(
			*presetIterator->second,
			fixture->waveformDurationMs,
			static_cast<std::size_t>(fixture->waveformSampleCount)
		);

		ASSERT_EQ(samples.size(), static_cast<std::size_t>(fixture->waveformSampleCount));

		for (const auto& checkpoint : fixture->waveformCheckpoints) {
			ASSERT_LT(static_cast<std::size_t>(checkpoint.sampleIndex), samples.size());
			for (const auto& [signalId, expectedValue] : checkpoint.expectedSignals) {
				ASSERT_TRUE(samples[static_cast<std::size_t>(checkpoint.sampleIndex)].signals.contains(signalId));
				EXPECT_NEAR(
					samples[static_cast<std::size_t>(checkpoint.sampleIndex)].signals.at(signalId),
					expectedValue,
					1e-3
				) << presetId << ":" << signalId;
			}
		}
	}
}

TEST(optoelectronics_photonics_parity_pack, applies_component_overrides_and_updates_scene_labels) {
	const auto indexedParityPack = visual_electronics_vulkan::indexOptoelectronicsPhotonicsParityPack(
		visual_electronics_vulkan::loadOptoelectronicsPhotonicsParityPack(optoelectronics_parity_pack_path())
	);
	const auto* preset = indexedParityPack.presetsById.at("led-forward-efficiency");
	const auto workingCircuit = visual_electronics_vulkan::buildWorkingCircuit(
		*preset,
		{{"sourceVoltage", 3.55}, {"driveCurrent", 20.0}}
	);

	const auto sourceIterator = std::find_if(
		workingCircuit.components.begin(),
		workingCircuit.components.end(),
		[](const visual_electronics_vulkan::OptoelectronicsComponentSpec& component) {
			return component.id == "sourceVoltage";
		}
	);
	const auto driveIterator = std::find_if(
		workingCircuit.components.begin(),
		workingCircuit.components.end(),
		[](const visual_electronics_vulkan::OptoelectronicsComponentSpec& component) {
			return component.id == "driveCurrent";
		}
	);
	const auto sourceLabelIterator = std::find_if(
		workingCircuit.scene.begin(),
		workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::OptoelectronicsScenePrimitive& primitive) {
			return primitive.componentId == "sourceVoltage";
		}
	);
	const auto driveLabelIterator = std::find_if(
		workingCircuit.scene.begin(),
		workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::OptoelectronicsScenePrimitive& primitive) {
			return primitive.componentId == "driveCurrent";
		}
	);

	ASSERT_NE(sourceIterator, workingCircuit.components.end());
	ASSERT_NE(driveIterator, workingCircuit.components.end());
	ASSERT_NE(sourceLabelIterator, workingCircuit.scene.end());
	ASSERT_NE(driveLabelIterator, workingCircuit.scene.end());

	EXPECT_DOUBLE_EQ(sourceIterator->value, 3.55);
	EXPECT_DOUBLE_EQ(driveIterator->value, 20.0);
	EXPECT_EQ(sourceLabelIterator->label, "Source 3.55 V");
	EXPECT_EQ(driveLabelIterator->label, "Drive current 20.0 mA");
}

TEST(semiconductor_interaction_state, creates_default_state_for_first_preset_with_phase_16_defaults) {
	const auto state = visual_electronics_vulkan::createSemiconductorInteractionState(
		visual_electronics_vulkan::loadSemiconductorMicroelectronicsParityPack(semiconductor_parity_pack_path())
	);

	EXPECT_EQ(state.activePresetId, "silicon-diode-forward-bias");
	EXPECT_EQ(state.selectedComponentId, "sourceVoltage");
	EXPECT_TRUE(state.componentOverrides.empty());
	EXPECT_DOUBLE_EQ(state.settings.durationMs, 6000.0);
	EXPECT_EQ(state.settings.sampleCount, 48U);
}

TEST(semiconductor_interaction_state, applies_component_overrides_and_rebuilds_snapshot) {
	auto state = visual_electronics_vulkan::createSemiconductorInteractionState(
		visual_electronics_vulkan::loadSemiconductorMicroelectronicsParityPack(semiconductor_parity_pack_path())
	);
	visual_electronics_vulkan::setSemiconductorComponentOverride(state, "sourceVoltage", 1.05);
	visual_electronics_vulkan::setSemiconductorComponentOverride(state, "thermalSlope", 28.0);

	const auto snapshot = visual_electronics_vulkan::buildSemiconductorInteractionSnapshot(state);
	const auto sourceIterator = std::find_if(
		snapshot.workingCircuit.components.begin(),
		snapshot.workingCircuit.components.end(),
		[](const visual_electronics_vulkan::SemiconductorComponentSpec& component) {
			return component.id == "sourceVoltage";
		}
	);
	const auto labelIterator = std::find_if(
		snapshot.workingCircuit.scene.begin(),
		snapshot.workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::SemiconductorScenePrimitive& primitive) {
			return primitive.componentId == "sourceVoltage";
		}
	);

	ASSERT_NE(sourceIterator, snapshot.workingCircuit.components.end());
	ASSERT_NE(labelIterator, snapshot.workingCircuit.scene.end());
	EXPECT_DOUBLE_EQ(sourceIterator->value, 1.05);
	EXPECT_EQ(labelIterator->label, "Source 1.05 V");
	EXPECT_EQ(snapshot.metrics[0].label, "Forward Current");
	EXPECT_EQ(snapshot.waveformSamples.size(), 48U);
	EXPECT_GT(snapshot.sceneGeometry.lineVertices.size(), 0U);
	EXPECT_GT(snapshot.sceneGeometry.triangleVertices.size(), 0U);
	EXPECT_NEAR(snapshot.waveformSamples.front().signals.at("voltage"), 0.0, 1e-6);
}

TEST(semiconductor_interaction_state, exports_updated_preset_and_fixture_from_working_state) {
	auto state = visual_electronics_vulkan::createSemiconductorInteractionState(
		visual_electronics_vulkan::loadSemiconductorMicroelectronicsParityPack(semiconductor_parity_pack_path()),
		"mosfet-gate-drive-cell"
	);
	visual_electronics_vulkan::setSemiconductorComponentOverride(state, "loadCurrent", 5.1);
	visual_electronics_vulkan::setSemiconductorWaveformSettings(state, 7000.0, 64U);

	const auto exportedParityPack = visual_electronics_vulkan::buildSemiconductorExportParityPack(state);
	const auto indexedExport = visual_electronics_vulkan::indexSemiconductorMicroelectronicsParityPack(exportedParityPack);
	const auto* exportedPreset = indexedExport.presetsById.at("mosfet-gate-drive-cell");
	const auto* exportedFixture = indexedExport.fixturesByPresetId.at("mosfet-gate-drive-cell");

	ASSERT_NE(exportedPreset, nullptr);
	ASSERT_NE(exportedFixture, nullptr);
	EXPECT_DOUBLE_EQ(exportedPreset->components[3].value, 5.1);
	EXPECT_EQ(exportedFixture->waveformSampleCount, 64);
	EXPECT_DOUBLE_EQ(exportedFixture->waveformDurationMs, 7000.0);
	EXPECT_FALSE(exportedFixture->waveformCheckpoints.empty());
	EXPECT_EQ(exportedFixture->expectedMetrics[0].label, "Gate Margin");
}

TEST(semiconductor_interaction_controls, cycles_presets_components_and_updates_selected_component_overrides) {
	auto state = visual_electronics_vulkan::createSemiconductorInteractionState(
		visual_electronics_vulkan::loadSemiconductorMicroelectronicsParityPack(semiconductor_parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applySemiconductorInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextPreset
	));
	EXPECT_EQ(state.activePresetId, "bjt-bias-network");
	EXPECT_EQ(state.selectedComponentId, "sourceVoltage");

	EXPECT_TRUE(visual_electronics_vulkan::applySemiconductorInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextComponent
	));
	EXPECT_EQ(state.selectedComponentId, "baseBias");

	const auto selectedComponentBefore = visual_electronics_vulkan::getSelectedSemiconductorInteractionComponent(state);
	EXPECT_TRUE(visual_electronics_vulkan::applySemiconductorInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseSelectedComponent
	));
	ASSERT_TRUE(state.componentOverrides.contains("baseBias"));
	EXPECT_DOUBLE_EQ(state.componentOverrides.at("baseBias"), selectedComponentBefore.value + 0.05);

	EXPECT_TRUE(visual_electronics_vulkan::applySemiconductorInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::previousPreset
	));
	EXPECT_EQ(state.activePresetId, "silicon-diode-forward-bias");
	EXPECT_EQ(state.selectedComponentId, "sourceVoltage");
	EXPECT_TRUE(state.componentOverrides.empty());
}

TEST(semiconductor_interaction_controls, adjusts_waveform_settings_and_builds_controls_summary) {
	auto state = visual_electronics_vulkan::createSemiconductorInteractionState(
		visual_electronics_vulkan::loadSemiconductorMicroelectronicsParityPack(semiconductor_parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applySemiconductorInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseDuration
	));
	EXPECT_TRUE(visual_electronics_vulkan::applySemiconductorInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::decreaseSampleCount
	));
	EXPECT_DOUBLE_EQ(state.settings.durationMs, 6500.0);
	EXPECT_EQ(state.settings.sampleCount, 40U);

	const auto summary = visual_electronics_vulkan::buildSemiconductorInteractionControlsSummary(state);
	EXPECT_NE(summary.find("Preset silicon-diode-forward-bias"), std::string::npos);
	EXPECT_NE(summary.find("Duration 6500"), std::string::npos);
	EXPECT_NE(summary.find("Samples 40"), std::string::npos);

	const auto snapshot = visual_electronics_vulkan::buildSemiconductorInteractionSnapshot(state);
	const auto runtimeStatus = visual_electronics_vulkan::buildSemiconductorInteractionRuntimeStatus(state, snapshot);
	EXPECT_NE(runtimeStatus.find("Preset silicon-diode-forward-bias"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Component Source"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Duration 6500.000 ms"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Samples 40"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Metrics"), std::string::npos);
}

TEST(optoelectronics_interaction_state, creates_default_state_for_first_preset_with_phase_18_defaults) {
	const auto state = visual_electronics_vulkan::createOptoelectronicsInteractionState(
		visual_electronics_vulkan::loadOptoelectronicsPhotonicsParityPack(optoelectronics_parity_pack_path())
	);

	EXPECT_EQ(state.activePresetId, "led-forward-efficiency");
	EXPECT_EQ(state.selectedComponentId, "sourceVoltage");
	EXPECT_TRUE(state.componentOverrides.empty());
	EXPECT_DOUBLE_EQ(state.settings.durationMs, 6000.0);
	EXPECT_EQ(state.settings.sampleCount, 48U);
}

TEST(optoelectronics_interaction_state, applies_component_overrides_and_rebuilds_snapshot) {
	auto state = visual_electronics_vulkan::createOptoelectronicsInteractionState(
		visual_electronics_vulkan::loadOptoelectronicsPhotonicsParityPack(optoelectronics_parity_pack_path())
	);
	visual_electronics_vulkan::setOptoelectronicsComponentOverride(state, "sourceVoltage", 3.55);
	visual_electronics_vulkan::setOptoelectronicsComponentOverride(state, "driveCurrent", 20.0);

	const auto snapshot = visual_electronics_vulkan::buildOptoelectronicsInteractionSnapshot(state);
	const auto sourceIterator = std::find_if(
		snapshot.workingCircuit.components.begin(),
		snapshot.workingCircuit.components.end(),
		[](const visual_electronics_vulkan::OptoelectronicsComponentSpec& component) {
			return component.id == "sourceVoltage";
		}
	);
	const auto labelIterator = std::find_if(
		snapshot.workingCircuit.scene.begin(),
		snapshot.workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::OptoelectronicsScenePrimitive& primitive) {
			return primitive.componentId == "sourceVoltage";
		}
	);

	ASSERT_NE(sourceIterator, snapshot.workingCircuit.components.end());
	ASSERT_NE(labelIterator, snapshot.workingCircuit.scene.end());
	EXPECT_DOUBLE_EQ(sourceIterator->value, 3.55);
	EXPECT_EQ(labelIterator->label, "Source 3.55 V");
	EXPECT_EQ(snapshot.metrics[0].label, "Optical Output");
	EXPECT_EQ(snapshot.waveformSamples.size(), 48U);
	EXPECT_GT(snapshot.sceneGeometry.lineVertices.size(), 0U);
	EXPECT_GT(snapshot.sceneGeometry.triangleVertices.size(), 0U);
	EXPECT_NEAR(snapshot.waveformSamples.front().signals.at("current"), 14.4, 1e-6);
}

TEST(optoelectronics_interaction_state, exports_updated_preset_and_fixture_from_working_state) {
	auto state = visual_electronics_vulkan::createOptoelectronicsInteractionState(
		visual_electronics_vulkan::loadOptoelectronicsPhotonicsParityPack(optoelectronics_parity_pack_path()),
		"laser-diode-driver-margin"
	);
	visual_electronics_vulkan::setOptoelectronicsComponentOverride(state, "biasCurrent", 34.0);
	visual_electronics_vulkan::setOptoelectronicsWaveformSettings(state, 7000.0, 64U);

	const auto exportedParityPack = visual_electronics_vulkan::buildOptoelectronicsExportParityPack(state);
	const auto indexedExport = visual_electronics_vulkan::indexOptoelectronicsPhotonicsParityPack(exportedParityPack);
	const auto* exportedPreset = indexedExport.presetsById.at("laser-diode-driver-margin");
	const auto* exportedFixture = indexedExport.fixturesByPresetId.at("laser-diode-driver-margin");

	ASSERT_NE(exportedPreset, nullptr);
	ASSERT_NE(exportedFixture, nullptr);
	EXPECT_DOUBLE_EQ(exportedPreset->components[1].value, 34.0);
	EXPECT_EQ(exportedFixture->waveformSampleCount, 64);
	EXPECT_DOUBLE_EQ(exportedFixture->waveformDurationMs, 7000.0);
	EXPECT_FALSE(exportedFixture->waveformCheckpoints.empty());
	EXPECT_EQ(exportedFixture->expectedMetrics[0].label, "Margin Current");
}

TEST(optoelectronics_interaction_controls, cycles_presets_components_and_updates_selected_component_overrides) {
	auto state = visual_electronics_vulkan::createOptoelectronicsInteractionState(
		visual_electronics_vulkan::loadOptoelectronicsPhotonicsParityPack(optoelectronics_parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applyOptoelectronicsInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextPreset
	));
	EXPECT_EQ(state.activePresetId, "photodiode-tia-sensing");
	EXPECT_EQ(state.selectedComponentId, "reverseBias");

	EXPECT_TRUE(visual_electronics_vulkan::applyOptoelectronicsInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextComponent
	));
	EXPECT_EQ(state.selectedComponentId, "opticalPowerMw");

	const auto selectedComponentBefore = visual_electronics_vulkan::getSelectedOptoelectronicsInteractionComponent(state);
	EXPECT_TRUE(visual_electronics_vulkan::applyOptoelectronicsInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseSelectedComponent
	));
	ASSERT_TRUE(state.componentOverrides.contains("opticalPowerMw"));
	EXPECT_DOUBLE_EQ(state.componentOverrides.at("opticalPowerMw"), selectedComponentBefore.value + 0.1);

	EXPECT_TRUE(visual_electronics_vulkan::applyOptoelectronicsInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::previousPreset
	));
	EXPECT_EQ(state.activePresetId, "led-forward-efficiency");
	EXPECT_EQ(state.selectedComponentId, "sourceVoltage");
	EXPECT_TRUE(state.componentOverrides.empty());
}

TEST(optoelectronics_interaction_controls, adjusts_waveform_settings_and_builds_controls_summary) {
	auto state = visual_electronics_vulkan::createOptoelectronicsInteractionState(
		visual_electronics_vulkan::loadOptoelectronicsPhotonicsParityPack(optoelectronics_parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applyOptoelectronicsInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseDuration
	));
	EXPECT_TRUE(visual_electronics_vulkan::applyOptoelectronicsInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::decreaseSampleCount
	));
	EXPECT_DOUBLE_EQ(state.settings.durationMs, 6500.0);
	EXPECT_EQ(state.settings.sampleCount, 40U);

	const auto summary = visual_electronics_vulkan::buildOptoelectronicsInteractionControlsSummary(state);
	EXPECT_NE(summary.find("Preset led-forward-efficiency"), std::string::npos);
	EXPECT_NE(summary.find("Duration 6500"), std::string::npos);
	EXPECT_NE(summary.find("Samples 40"), std::string::npos);

	const auto snapshot = visual_electronics_vulkan::buildOptoelectronicsInteractionSnapshot(state);
	const auto runtimeStatus = visual_electronics_vulkan::buildOptoelectronicsInteractionRuntimeStatus(state, snapshot);
	EXPECT_NE(runtimeStatus.find("Preset led-forward-efficiency"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Component Source"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Duration 6500.000 ms"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Samples 40"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Metrics"), std::string::npos);
}

TEST(pcb_interaction_state, creates_default_state_for_first_preset_with_phase_20_defaults) {
	const auto state = visual_electronics_vulkan::createPcbInteractionState(
		visual_electronics_vulkan::loadPcbDesignParityPack(pcb_design_parity_pack_path())
	);

	EXPECT_EQ(state.activePresetId, "differential-pair-impedance");
	EXPECT_EQ(state.selectedComponentId, "traceWidth");
	EXPECT_TRUE(state.componentOverrides.empty());
	EXPECT_DOUBLE_EQ(state.settings.durationMs, 6000.0);
	EXPECT_EQ(state.settings.sampleCount, 9U);
}

TEST(pcb_interaction_state, applies_component_overrides_and_rebuilds_snapshot) {
	auto state = visual_electronics_vulkan::createPcbInteractionState(
		visual_electronics_vulkan::loadPcbDesignParityPack(pcb_design_parity_pack_path())
	);
	visual_electronics_vulkan::setPcbComponentOverride(state, "traceWidth", 0.22);
	visual_electronics_vulkan::setPcbComponentOverride(state, "routeLength", 52.0);

	const auto snapshot = visual_electronics_vulkan::buildPcbInteractionSnapshot(state);
	const auto traceIterator = std::find_if(
		snapshot.workingCircuit.components.begin(),
		snapshot.workingCircuit.components.end(),
		[](const visual_electronics_vulkan::PcbDesignComponentSpec& component) {
			return component.id == "traceWidth";
		}
	);
	const auto labelIterator = std::find_if(
		snapshot.workingCircuit.scene.begin(),
		snapshot.workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::PcbDesignScenePrimitive& primitive) {
			return primitive.componentId == "traceWidth";
		}
	);

	ASSERT_NE(traceIterator, snapshot.workingCircuit.components.end());
	ASSERT_NE(labelIterator, snapshot.workingCircuit.scene.end());
	EXPECT_DOUBLE_EQ(traceIterator->value, 0.22);
	EXPECT_EQ(labelIterator->label, "Trace width 0.22 mm");
	EXPECT_EQ(snapshot.metrics[0].label, "Differential Impedance");
	EXPECT_EQ(snapshot.waveformSamples.size(), 9U);
	EXPECT_GT(snapshot.sceneGeometry.lineVertices.size(), 0U);
	EXPECT_GT(snapshot.sceneGeometry.triangleVertices.size(), 0U);
	EXPECT_NEAR(snapshot.waveformSamples.front().signals.at("impedance"), 54.76, 1e-6);
}

TEST(pcb_interaction_state, exports_updated_preset_and_fixture_from_working_state) {
	auto state = visual_electronics_vulkan::createPcbInteractionState(
		visual_electronics_vulkan::loadPcbDesignParityPack(pcb_design_parity_pack_path()),
		"emi-crosstalk-guarding"
	);
	visual_electronics_vulkan::setPcbComponentOverride(state, "guardTraceWidth", 0.31);
	visual_electronics_vulkan::setPcbWaveformSettings(state, 7000.0, 13U);

	const auto exportedParityPack = visual_electronics_vulkan::buildPcbExportParityPack(state);
	const auto indexedExport = visual_electronics_vulkan::indexPcbDesignParityPack(exportedParityPack);
	const auto* exportedPreset = indexedExport.presetsById.at("emi-crosstalk-guarding");
	const auto* exportedFixture = indexedExport.fixturesByPresetId.at("emi-crosstalk-guarding");

	ASSERT_NE(exportedPreset, nullptr);
	ASSERT_NE(exportedFixture, nullptr);
	EXPECT_DOUBLE_EQ(exportedPreset->components[1].value, 0.31);
	EXPECT_EQ(exportedFixture->waveformSampleCount, 13);
	EXPECT_DOUBLE_EQ(exportedFixture->waveformDurationMs, 7000.0);
	EXPECT_FALSE(exportedFixture->waveformCheckpoints.empty());
	EXPECT_EQ(exportedFixture->expectedMetrics[0].label, "Crosstalk");
}

TEST(pcb_interaction_controls, cycles_presets_components_and_updates_selected_component_overrides) {
	auto state = visual_electronics_vulkan::createPcbInteractionState(
		visual_electronics_vulkan::loadPcbDesignParityPack(pcb_design_parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applyPcbInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextPreset
	));
	EXPECT_EQ(state.activePresetId, "decoupling-return-path");
	EXPECT_EQ(state.selectedComponentId, "decouplingCapacitance");

	EXPECT_TRUE(visual_electronics_vulkan::applyPcbInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextComponent
	));
	EXPECT_EQ(state.selectedComponentId, "viaCount");

	const auto selectedComponentBefore = visual_electronics_vulkan::getSelectedPcbInteractionComponent(state);
	EXPECT_TRUE(visual_electronics_vulkan::applyPcbInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseSelectedComponent
	));
	ASSERT_TRUE(state.componentOverrides.contains("viaCount"));
	EXPECT_DOUBLE_EQ(state.componentOverrides.at("viaCount"), selectedComponentBefore.value + 1.0);

	EXPECT_TRUE(visual_electronics_vulkan::applyPcbInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::previousPreset
	));
	EXPECT_EQ(state.activePresetId, "differential-pair-impedance");
	EXPECT_EQ(state.selectedComponentId, "traceWidth");
	EXPECT_TRUE(state.componentOverrides.empty());
}

TEST(pcb_interaction_controls, adjusts_waveform_settings_and_builds_controls_summary) {
	auto state = visual_electronics_vulkan::createPcbInteractionState(
		visual_electronics_vulkan::loadPcbDesignParityPack(pcb_design_parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applyPcbInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseDuration
	));
	EXPECT_TRUE(visual_electronics_vulkan::applyPcbInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseSampleCount
	));
	EXPECT_DOUBLE_EQ(state.settings.durationMs, 6500.0);
	EXPECT_EQ(state.settings.sampleCount, 10U);

	const auto summary = visual_electronics_vulkan::buildPcbInteractionControlsSummary(state);
	EXPECT_NE(summary.find("Preset differential-pair-impedance"), std::string::npos);
	EXPECT_NE(summary.find("Duration 6500"), std::string::npos);
	EXPECT_NE(summary.find("Samples 10"), std::string::npos);

	const auto snapshot = visual_electronics_vulkan::buildPcbInteractionSnapshot(state);
	const auto runtimeStatus = visual_electronics_vulkan::buildPcbInteractionRuntimeStatus(state, snapshot);
	EXPECT_NE(runtimeStatus.find("Preset differential-pair-impedance"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Component Trace width"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Duration 6500.000 ms"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Samples 10"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Metrics"), std::string::npos);
}

TEST(control_interaction_state, creates_default_state_for_first_preset_with_phase_14_defaults) {
	const auto state = visual_electronics_vulkan::createControlInteractionState(
		visual_electronics_vulkan::loadControlSystemsParityPack(control_parity_pack_path())
	);

	EXPECT_EQ(state.activePresetId, "pi-speed-tracking");
	EXPECT_EQ(state.selectedComponentId, "kp");
	EXPECT_TRUE(state.componentOverrides.empty());
	EXPECT_DOUBLE_EQ(state.settings.durationMs, 6000.0);
	EXPECT_EQ(state.settings.sampleCount, 48U);
}

TEST(control_interaction_state, applies_component_overrides_and_rebuilds_snapshot) {
	auto state = visual_electronics_vulkan::createControlInteractionState(
		visual_electronics_vulkan::loadControlSystemsParityPack(control_parity_pack_path())
	);
	visual_electronics_vulkan::setControlComponentOverride(state, "kp", 2.1);
	visual_electronics_vulkan::setControlComponentOverride(state, "plantTau", 1.2);

	const auto snapshot = visual_electronics_vulkan::buildControlInteractionSnapshot(state);
	const auto kpIterator = std::find_if(
		snapshot.workingCircuit.components.begin(),
		snapshot.workingCircuit.components.end(),
		[](const visual_electronics_vulkan::ControlComponentSpec& component) {
			return component.id == "kp";
		}
	);
	const auto labelIterator = std::find_if(
		snapshot.workingCircuit.scene.begin(),
		snapshot.workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::ControlScenePrimitive& primitive) {
			return primitive.componentId == "kp";
		}
	);

	ASSERT_NE(kpIterator, snapshot.workingCircuit.components.end());
	ASSERT_NE(labelIterator, snapshot.workingCircuit.scene.end());
	EXPECT_DOUBLE_EQ(kpIterator->value, 2.1);
	EXPECT_EQ(labelIterator->label, "Kp 2.10");
	EXPECT_EQ(snapshot.metrics[0].label, "Rise Time");
	EXPECT_EQ(snapshot.waveformSamples.size(), 48U);
	EXPECT_GT(snapshot.sceneGeometry.lineVertices.size(), 0U);
	EXPECT_GT(snapshot.sceneGeometry.triangleVertices.size(), 0U);
	EXPECT_NEAR(snapshot.waveformSamples.front().signals.at("setpoint"), 1.1, 1e-6);
}

TEST(control_interaction_state, exports_updated_preset_and_fixture_from_working_state) {
	auto state = visual_electronics_vulkan::createControlInteractionState(
		visual_electronics_vulkan::loadControlSystemsParityPack(control_parity_pack_path()),
		"load-disturbance-rejection"
	);
	visual_electronics_vulkan::setControlComponentOverride(state, "disturbance", 0.35);
	visual_electronics_vulkan::setControlWaveformSettings(state, 7000.0, 64U);

	const auto exportedParityPack = visual_electronics_vulkan::buildControlExportParityPack(state);
	const auto indexedExport = visual_electronics_vulkan::indexControlSystemsParityPack(exportedParityPack);
	const auto* exportedPreset = indexedExport.presetsById.at("load-disturbance-rejection");
	const auto* exportedFixture = indexedExport.fixturesByPresetId.at("load-disturbance-rejection");

	ASSERT_NE(exportedPreset, nullptr);
	ASSERT_NE(exportedFixture, nullptr);
	EXPECT_DOUBLE_EQ(exportedPreset->components[6].value, 0.35);
	EXPECT_EQ(exportedFixture->waveformSampleCount, 64);
	EXPECT_DOUBLE_EQ(exportedFixture->waveformDurationMs, 7000.0);
	EXPECT_FALSE(exportedFixture->waveformCheckpoints.empty());
	EXPECT_EQ(exportedFixture->expectedMetrics[0].label, "Rise Time");
}

TEST(control_interaction_controls, cycles_presets_components_and_updates_selected_component_overrides) {
	auto state = visual_electronics_vulkan::createControlInteractionState(
		visual_electronics_vulkan::loadControlSystemsParityPack(control_parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applyControlInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextPreset
	));
	EXPECT_EQ(state.activePresetId, "pid-position-servo");
	EXPECT_EQ(state.selectedComponentId, "kp");

	EXPECT_TRUE(visual_electronics_vulkan::applyControlInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextComponent
	));
	EXPECT_EQ(state.selectedComponentId, "ki");

	const auto selectedComponentBefore = visual_electronics_vulkan::getSelectedControlInteractionComponent(state);
	EXPECT_TRUE(visual_electronics_vulkan::applyControlInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseSelectedComponent
	));
	ASSERT_TRUE(state.componentOverrides.contains("ki"));
	EXPECT_DOUBLE_EQ(state.componentOverrides.at("ki"), selectedComponentBefore.value + 0.1);

	EXPECT_TRUE(visual_electronics_vulkan::applyControlInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::previousPreset
	));
	EXPECT_EQ(state.activePresetId, "pi-speed-tracking");
	EXPECT_EQ(state.selectedComponentId, "kp");
	EXPECT_TRUE(state.componentOverrides.empty());
}

TEST(control_interaction_controls, adjusts_waveform_settings_and_builds_controls_summary) {
	auto state = visual_electronics_vulkan::createControlInteractionState(
		visual_electronics_vulkan::loadControlSystemsParityPack(control_parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applyControlInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseDuration
	));
	EXPECT_TRUE(visual_electronics_vulkan::applyControlInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::decreaseSampleCount
	));
	EXPECT_DOUBLE_EQ(state.settings.durationMs, 6500.0);
	EXPECT_EQ(state.settings.sampleCount, 40U);

	const auto summary = visual_electronics_vulkan::buildControlInteractionControlsSummary(state);
	EXPECT_NE(summary.find("Preset pi-speed-tracking"), std::string::npos);
	EXPECT_NE(summary.find("Duration 6500"), std::string::npos);
	EXPECT_NE(summary.find("Samples 40"), std::string::npos);

	const auto snapshot = visual_electronics_vulkan::buildControlInteractionSnapshot(state);
	const auto runtimeStatus = visual_electronics_vulkan::buildControlInteractionRuntimeStatus(state, snapshot);
	EXPECT_NE(runtimeStatus.find("Preset pi-speed-tracking"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Component Kp"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Duration 6500.000 ms"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Samples 40"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Metrics"), std::string::npos);
}

TEST(battery_management_parity_pack, loads_phase_11_contract_from_json) {
	const auto parityPack = visual_electronics_vulkan::loadBatteryParityPack(battery_parity_pack_path());

	EXPECT_EQ(parityPack.formatVersion, "phase-11-battery-management-v1");
	EXPECT_EQ(parityPack.domain, "battery-management");
	EXPECT_EQ(parityPack.generatedAt, "2026-06-06T00:00:00.000Z");
	EXPECT_EQ(parityPack.presets.size(), 6U);
	EXPECT_EQ(parityPack.fixtures.size(), 6U);
}

TEST(battery_management_parity_pack, serializes_and_parses_phase_11_contract_roundtrip) {
	const auto parityPack = visual_electronics_vulkan::loadBatteryParityPack(battery_parity_pack_path());
	const auto serializedParityPack = visual_electronics_vulkan::serializeBatteryParityPack(parityPack);
	const auto reparsedParityPack = visual_electronics_vulkan::parseBatteryParityPack(serializedParityPack);

	EXPECT_EQ(reparsedParityPack.formatVersion, parityPack.formatVersion);
	EXPECT_EQ(reparsedParityPack.domain, parityPack.domain);
	EXPECT_EQ(reparsedParityPack.generatedAt, parityPack.generatedAt);
	ASSERT_EQ(reparsedParityPack.presets.size(), parityPack.presets.size());
	ASSERT_EQ(reparsedParityPack.fixtures.size(), parityPack.fixtures.size());
	EXPECT_EQ(reparsedParityPack.presets[0].id, parityPack.presets[0].id);
	EXPECT_EQ(reparsedParityPack.presets[0].waveform.signalOrder.size(), parityPack.presets[0].waveform.signalOrder.size());
	EXPECT_EQ(reparsedParityPack.fixtures[0].waveformCheckpoints[0].expectedSignals.size(), parityPack.fixtures[0].waveformCheckpoints[0].expectedSignals.size());
}

TEST(battery_management_parity_pack, indexes_presets_and_fixtures_by_id) {
	auto indexedParityPack = visual_electronics_vulkan::indexBatteryParityPack(
		visual_electronics_vulkan::loadBatteryParityPack(battery_parity_pack_path())
	);

	ASSERT_TRUE(indexedParityPack.presetsById.contains("cell-monitoring-baseline"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("passive-balancing-pack"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("active-balancing-transfer"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("pack-protection-trip"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("soc-estimation-drive-cycle"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("thermal-derating-charge"));
	ASSERT_TRUE(indexedParityPack.fixturesByPresetId.contains("thermal-derating-charge"));

	EXPECT_EQ(indexedParityPack.fixturesByPresetId.at("cell-monitoring-baseline")->waveformSampleCount, 9);
	EXPECT_DOUBLE_EQ(indexedParityPack.fixturesByPresetId.at("soc-estimation-drive-cycle")->waveformDurationMs, 60000);
	EXPECT_EQ(indexedParityPack.presetsById.at("pack-protection-trip")->waveform.signalOrder[0], "faultCurrent");
}

TEST(battery_management_parity_pack, rejects_fixture_referencing_unknown_preset) {
	const std::string invalidParityPack = R"json({
		"formatVersion": "phase-11-battery-management-v1",
		"domain": "battery-management",
		"generatedAt": "2026-06-06T00:00:00.000Z",
		"presets": [
			{
				"id": "cell-monitoring-baseline",
				"title": "Cell Monitoring Baseline",
				"summary": "Battery baseline.",
				"usageFrequency": "daily",
				"analysisFocus": "monitoring",
				"components": [],
				"scene": [],
				"learningGoals": [],
				"waveform": { "type": "cell-monitoring", "signalOrder": ["cellMax"], "sampleRateHz": 200 }
			}
		],
		"fixtures": [
			{
				"presetId": "missing-preset",
				"expectedMetrics": [],
				"waveformSampleCount": 9,
				"waveformDurationMs": 40,
				"waveformCheckpoints": [
					{ "sampleIndex": 0, "expectedSignals": { "cellMax": 3.95 } }
				]
			}
		]
	})json";

	EXPECT_THROW(
		{
			const auto parityPack = visual_electronics_vulkan::parseBatteryParityPack(invalidParityPack);
			(void)visual_electronics_vulkan::indexBatteryParityPack(parityPack);
		},
		std::invalid_argument
	);
}

TEST(battery_management_parity_pack, matches_metric_fixtures_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexBatteryParityPack(
		visual_electronics_vulkan::loadBatteryParityPack(battery_parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto metrics = visual_electronics_vulkan::calculateMetrics(*presetIterator->second);
		ASSERT_EQ(metrics.size(), fixture->expectedMetrics.size());

		for (std::size_t index = 0; index < metrics.size(); ++index) {
			EXPECT_EQ(metrics[index].label, fixture->expectedMetrics[index].label);
			EXPECT_EQ(metrics[index].unit, fixture->expectedMetrics[index].unit);
			EXPECT_NEAR(metrics[index].value, fixture->expectedMetrics[index].value, 1e-6);
		}
	}
}

TEST(battery_management_parity_pack, matches_waveform_checkpoints_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexBatteryParityPack(
		visual_electronics_vulkan::loadBatteryParityPack(battery_parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto samples = visual_electronics_vulkan::generateWaveformSamples(
			*presetIterator->second,
			fixture->waveformDurationMs,
			static_cast<std::size_t>(fixture->waveformSampleCount)
		);

		ASSERT_EQ(samples.size(), static_cast<std::size_t>(fixture->waveformSampleCount));

		for (const auto& checkpoint : fixture->waveformCheckpoints) {
			ASSERT_LT(static_cast<std::size_t>(checkpoint.sampleIndex), samples.size());
			for (const auto& [signalId, expectedValue] : checkpoint.expectedSignals) {
				ASSERT_TRUE(samples[static_cast<std::size_t>(checkpoint.sampleIndex)].signals.contains(signalId));
				EXPECT_NEAR(
					samples[static_cast<std::size_t>(checkpoint.sampleIndex)].signals.at(signalId),
					expectedValue,
					1e-3
				) << presetId << ":" << signalId;
			}
		}
	}
}

TEST(battery_management_parity_pack, applies_component_overrides_and_updates_scene_labels) {
	const auto indexedParityPack = visual_electronics_vulkan::indexBatteryParityPack(
		visual_electronics_vulkan::loadBatteryParityPack(battery_parity_pack_path())
	);
	const auto* matchingPreset = indexedParityPack.presetsById.at("thermal-derating-charge");
	const auto workingCircuit = visual_electronics_vulkan::buildWorkingCircuit(
		*matchingPreset,
		{{"chargeCurrent", 51.4}, {"packTemp", 130.0}, {"airflow", -10.0}}
	);

	const auto currentIterator = std::find_if(
		workingCircuit.components.begin(),
		workingCircuit.components.end(),
		[](const visual_electronics_vulkan::BatteryComponentSpec& component) {
			return component.id == "chargeCurrent";
		}
	);
	const auto tempIterator = std::find_if(
		workingCircuit.components.begin(),
		workingCircuit.components.end(),
		[](const visual_electronics_vulkan::BatteryComponentSpec& component) {
			return component.id == "packTemp";
		}
	);
	const auto airflowIterator = std::find_if(
		workingCircuit.components.begin(),
		workingCircuit.components.end(),
		[](const visual_electronics_vulkan::BatteryComponentSpec& component) {
			return component.id == "airflow";
		}
	);
	const auto currentLabelIterator = std::find_if(
		workingCircuit.scene.begin(),
		workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::BatteryScenePrimitive& primitive) {
			return primitive.componentId == "chargeCurrent";
		}
	);
	const auto tempLabelIterator = std::find_if(
		workingCircuit.scene.begin(),
		workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::BatteryScenePrimitive& primitive) {
			return primitive.componentId == "packTemp";
		}
	);
	const auto airflowLabelIterator = std::find_if(
		workingCircuit.scene.begin(),
		workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::BatteryScenePrimitive& primitive) {
			return primitive.componentId == "airflow";
		}
	);

	ASSERT_NE(currentIterator, workingCircuit.components.end());
	ASSERT_NE(tempIterator, workingCircuit.components.end());
	ASSERT_NE(airflowIterator, workingCircuit.components.end());
	ASSERT_NE(currentLabelIterator, workingCircuit.scene.end());
	ASSERT_NE(tempLabelIterator, workingCircuit.scene.end());
	ASSERT_NE(airflowLabelIterator, workingCircuit.scene.end());
	EXPECT_DOUBLE_EQ(currentIterator->value, 51.4);
	EXPECT_DOUBLE_EQ(tempIterator->value, 120.0);
	EXPECT_DOUBLE_EQ(airflowIterator->value, 0.0);
	EXPECT_EQ(currentLabelIterator->label, "Requested current 51.40 A");
	EXPECT_EQ(tempLabelIterator->label, "Pack temp 120.00 degC");
	EXPECT_EQ(airflowLabelIterator->label, "Airflow assist 0.00 %");
}

TEST(power_electronics_parity_pack, loads_phase_9_contract_from_json) {
	const auto parityPack = visual_electronics_vulkan::loadPowerParityPack(power_parity_pack_path());

	EXPECT_EQ(parityPack.formatVersion, "phase-9-power-electronics-v1");
	EXPECT_EQ(parityPack.domain, "power-electronics");
	EXPECT_EQ(parityPack.generatedAt, "2026-06-05T00:00:00.000Z");
	EXPECT_EQ(parityPack.presets.size(), 7U);
	EXPECT_EQ(parityPack.fixtures.size(), 7U);
}

TEST(power_electronics_parity_pack, serializes_and_parses_phase_9_contract_roundtrip) {
	const auto parityPack = visual_electronics_vulkan::loadPowerParityPack(power_parity_pack_path());
	const auto serializedParityPack = visual_electronics_vulkan::serializePowerParityPack(parityPack);
	const auto reparsedParityPack = visual_electronics_vulkan::parsePowerParityPack(serializedParityPack);

	EXPECT_EQ(reparsedParityPack.formatVersion, parityPack.formatVersion);
	EXPECT_EQ(reparsedParityPack.domain, parityPack.domain);
	EXPECT_EQ(reparsedParityPack.generatedAt, parityPack.generatedAt);
	ASSERT_EQ(reparsedParityPack.presets.size(), parityPack.presets.size());
	ASSERT_EQ(reparsedParityPack.fixtures.size(), parityPack.fixtures.size());
	EXPECT_EQ(reparsedParityPack.presets[0].id, parityPack.presets[0].id);
	EXPECT_EQ(reparsedParityPack.presets[0].waveform.signalOrder.size(), parityPack.presets[0].waveform.signalOrder.size());
	EXPECT_EQ(reparsedParityPack.fixtures[0].waveformCheckpoints[0].expectedSignals.size(), parityPack.fixtures[0].waveformCheckpoints[0].expectedSignals.size());
}

TEST(power_electronics_parity_pack, indexes_presets_and_fixtures_by_id) {
	auto indexedParityPack = visual_electronics_vulkan::indexPowerParityPack(
		visual_electronics_vulkan::loadPowerParityPack(power_parity_pack_path())
	);

	ASSERT_TRUE(indexedParityPack.presetsById.contains("buck-converter-basics"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("boost-converter-basics"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("buck-boost-converter"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("single-phase-inverter"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("motor-drive-pwm"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("pfc-boost-stage"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("thermal-design-power-stage"));
	ASSERT_TRUE(indexedParityPack.fixturesByPresetId.contains("thermal-design-power-stage"));

	EXPECT_EQ(indexedParityPack.fixturesByPresetId.at("single-phase-inverter")->waveformSampleCount, 9);
	EXPECT_DOUBLE_EQ(indexedParityPack.fixturesByPresetId.at("boost-converter-basics")->waveformDurationUs, 6.667);
	EXPECT_EQ(indexedParityPack.presetsById.at("pfc-boost-stage")->waveform.signalOrder[0], "lineVoltage");
}

TEST(power_electronics_parity_pack, rejects_fixture_referencing_unknown_preset) {
	const std::string invalidParityPack = R"json({
		"formatVersion": "phase-9-power-electronics-v1",
		"domain": "power-electronics",
		"generatedAt": "2026-06-05T00:00:00.000Z",
		"presets": [
			{
				"id": "buck-converter-basics",
				"title": "Buck Converter Basics",
				"summary": "Power baseline.",
				"usageFrequency": "daily",
				"analysisFocus": "conversion",
				"components": [],
				"scene": [],
				"learningGoals": [],
				"waveform": { "type": "buck-converter", "signalOrder": ["gate"], "switchingFrequencyHz": 200000 }
			}
		],
		"fixtures": [
			{
				"presetId": "missing-preset",
				"expectedMetrics": [],
				"waveformSampleCount": 11,
				"waveformDurationUs": 5,
				"waveformCheckpoints": [
					{ "sampleIndex": 0, "expectedSignals": { "gate": 1.0 } }
				]
			}
		]
	})json";

	EXPECT_THROW(
		{
			const auto parityPack = visual_electronics_vulkan::parsePowerParityPack(invalidParityPack);
			(void)visual_electronics_vulkan::indexPowerParityPack(parityPack);
		},
		std::invalid_argument
	);
}

TEST(power_electronics_parity_pack, matches_metric_fixtures_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexPowerParityPack(
		visual_electronics_vulkan::loadPowerParityPack(power_parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto metrics = visual_electronics_vulkan::calculateMetrics(*presetIterator->second);
		ASSERT_EQ(metrics.size(), fixture->expectedMetrics.size());

		for (std::size_t index = 0; index < metrics.size(); ++index) {
			EXPECT_EQ(metrics[index].label, fixture->expectedMetrics[index].label);
			EXPECT_EQ(metrics[index].unit, fixture->expectedMetrics[index].unit);
			EXPECT_NEAR(metrics[index].value, fixture->expectedMetrics[index].value, 1e-6);
		}
	}
}

TEST(power_electronics_parity_pack, matches_waveform_checkpoints_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexPowerParityPack(
		visual_electronics_vulkan::loadPowerParityPack(power_parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto samples = visual_electronics_vulkan::generateWaveformSamples(
			*presetIterator->second,
			fixture->waveformDurationUs,
			static_cast<std::size_t>(fixture->waveformSampleCount)
		);

		ASSERT_EQ(samples.size(), static_cast<std::size_t>(fixture->waveformSampleCount));

		for (const auto& checkpoint : fixture->waveformCheckpoints) {
			ASSERT_LT(static_cast<std::size_t>(checkpoint.sampleIndex), samples.size());
			for (const auto& [signalId, expectedValue] : checkpoint.expectedSignals) {
				ASSERT_TRUE(samples[static_cast<std::size_t>(checkpoint.sampleIndex)].signals.contains(signalId));
				EXPECT_NEAR(
					samples[static_cast<std::size_t>(checkpoint.sampleIndex)].signals.at(signalId),
					expectedValue,
					1e-3
				) << presetId << ":" << signalId;
			}
		}
	}
}

TEST(power_electronics_parity_pack, applies_component_overrides_and_updates_scene_labels) {
	const auto indexedParityPack = visual_electronics_vulkan::indexPowerParityPack(
		visual_electronics_vulkan::loadPowerParityPack(power_parity_pack_path())
	);
	const auto* matchingPreset = indexedParityPack.presetsById.at("buck-converter-basics");
	const auto workingCircuit = visual_electronics_vulkan::buildWorkingCircuit(
		*matchingPreset,
		{{"vin", 28.5}, {"load", 4.2}}
	);

	const auto sourceIterator = std::find_if(
		workingCircuit.components.begin(),
		workingCircuit.components.end(),
		[](const visual_electronics_vulkan::PowerComponentSpec& component) {
			return component.id == "vin";
		}
	);
	const auto loadIterator = std::find_if(
		workingCircuit.components.begin(),
		workingCircuit.components.end(),
		[](const visual_electronics_vulkan::PowerComponentSpec& component) {
			return component.id == "load";
		}
	);
	const auto sourceLabelIterator = std::find_if(
		workingCircuit.scene.begin(),
		workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::PowerScenePrimitive& primitive) {
			return primitive.componentId == "vin";
		}
	);
	const auto loadLabelIterator = std::find_if(
		workingCircuit.scene.begin(),
		workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::PowerScenePrimitive& primitive) {
			return primitive.componentId == "load";
		}
	);

	ASSERT_NE(sourceIterator, workingCircuit.components.end());
	ASSERT_NE(loadIterator, workingCircuit.components.end());
	ASSERT_NE(sourceLabelIterator, workingCircuit.scene.end());
	ASSERT_NE(loadLabelIterator, workingCircuit.scene.end());
	EXPECT_DOUBLE_EQ(sourceIterator->value, 28.5);
	EXPECT_DOUBLE_EQ(loadIterator->value, 4.2);
	EXPECT_EQ(sourceLabelIterator->label, "Vin 28.50 V");
	EXPECT_EQ(loadLabelIterator->label, "Rload 4.20 Ohm");
}

TEST(rf_parity_pack, loads_phase_7_contract_from_json) {
	const auto parityPack = visual_electronics_vulkan::loadRfParityPack(rf_parity_pack_path());

	EXPECT_EQ(parityPack.formatVersion, "phase-7-rf-microwave-v1");
	EXPECT_EQ(parityPack.domain, "rf-microwave");
	EXPECT_EQ(parityPack.generatedAt, "2026-06-05T00:00:00.000Z");
	EXPECT_EQ(parityPack.presets.size(), 7U);
	EXPECT_EQ(parityPack.fixtures.size(), 7U);
}

TEST(rf_parity_pack, serializes_and_parses_phase_7_contract_roundtrip) {
	const auto parityPack = visual_electronics_vulkan::loadRfParityPack(rf_parity_pack_path());
	const auto serializedParityPack = visual_electronics_vulkan::serializeRfParityPack(parityPack);
	const auto reparsedParityPack = visual_electronics_vulkan::parseRfParityPack(serializedParityPack);

	EXPECT_EQ(reparsedParityPack.formatVersion, parityPack.formatVersion);
	EXPECT_EQ(reparsedParityPack.domain, parityPack.domain);
	EXPECT_EQ(reparsedParityPack.generatedAt, parityPack.generatedAt);
	ASSERT_EQ(reparsedParityPack.presets.size(), parityPack.presets.size());
	ASSERT_EQ(reparsedParityPack.fixtures.size(), parityPack.fixtures.size());
	EXPECT_EQ(reparsedParityPack.presets[0].id, parityPack.presets[0].id);
	EXPECT_EQ(reparsedParityPack.presets[0].waveform.signalOrder.size(), parityPack.presets[0].waveform.signalOrder.size());
	EXPECT_EQ(reparsedParityPack.presets[0].sweep.traceOrder.size(), parityPack.presets[0].sweep.traceOrder.size());
	EXPECT_EQ(reparsedParityPack.fixtures[0].waveformCheckpoints[0].expectedSignals.size(), parityPack.fixtures[0].waveformCheckpoints[0].expectedSignals.size());
	EXPECT_EQ(reparsedParityPack.fixtures[0].sweepCheckpoints[0].expectedTraces.size(), parityPack.fixtures[0].sweepCheckpoints[0].expectedTraces.size());
}

TEST(rf_parity_pack, indexes_presets_and_fixtures_by_id) {
	auto indexedParityPack = visual_electronics_vulkan::indexRfParityPack(
		visual_electronics_vulkan::loadRfParityPack(rf_parity_pack_path())
	);

	ASSERT_TRUE(indexedParityPack.presetsById.contains("impedance-matching-l-network"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("rf-band-pass-filter"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("transmission-line-mismatch"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("rf-gain-stage"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("mixer-downconversion"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("am-modulation-link"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("antenna-match-basics"));
	ASSERT_TRUE(indexedParityPack.fixturesByPresetId.contains("antenna-match-basics"));

	EXPECT_EQ(indexedParityPack.fixturesByPresetId.at("mixer-downconversion")->sweepSampleCount, 11);
	EXPECT_DOUBLE_EQ(indexedParityPack.fixturesByPresetId.at("rf-band-pass-filter")->waveformDurationNs, 12.0);
	EXPECT_EQ(indexedParityPack.presetsById.at("transmission-line-mismatch")->sweep.traceOrder[0], "phaseDeg");
}

TEST(rf_parity_pack, rejects_fixture_referencing_unknown_preset) {
	const std::string invalidParityPack = R"json({
		"formatVersion": "phase-7-rf-microwave-v1",
		"domain": "rf-microwave",
		"generatedAt": "2026-06-05T00:00:00.000Z",
		"presets": [
			{
				"id": "impedance-matching-l-network",
				"title": "Impedance Matching Network",
				"summary": "RF baseline.",
				"usageFrequency": "daily",
				"analysisFocus": "matching",
				"components": [],
				"scene": [],
				"learningGoals": [],
				"waveform": { "type": "impedance-matching", "signalOrder": ["incident"], "propagationDelayNs": 0.8 },
				"sweep": { "type": "return-loss-sweep", "startMHz": 2100, "stopMHz": 2700, "sampleCount": 11, "traceOrder": ["returnLossDb"] }
			}
		],
		"fixtures": [
			{
				"presetId": "missing-preset",
				"expectedMetrics": [],
				"waveformSampleCount": 11,
				"waveformDurationNs": 4,
				"waveformCheckpoints": [
					{ "sampleIndex": 0, "expectedSignals": { "incident": 1.0 } }
				],
				"sweepSampleCount": 11,
				"sweepCheckpoints": [
					{ "sampleIndex": 0, "expectedTraces": { "returnLossDb": 11.366 } }
				]
			}
		]
	})json";

	EXPECT_THROW(
		{
			const auto parityPack = visual_electronics_vulkan::parseRfParityPack(invalidParityPack);
			(void)visual_electronics_vulkan::indexRfParityPack(parityPack);
		},
		std::invalid_argument
	);
}

TEST(rf_parity_pack, matches_metric_fixtures_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexRfParityPack(
		visual_electronics_vulkan::loadRfParityPack(rf_parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto metrics = visual_electronics_vulkan::calculateMetrics(*presetIterator->second);
		ASSERT_EQ(metrics.size(), fixture->expectedMetrics.size());

		for (std::size_t index = 0; index < metrics.size(); ++index) {
			EXPECT_EQ(metrics[index].label, fixture->expectedMetrics[index].label);
			EXPECT_EQ(metrics[index].unit, fixture->expectedMetrics[index].unit);
			EXPECT_NEAR(metrics[index].value, fixture->expectedMetrics[index].value, 1e-6);
		}
	}
}

TEST(rf_parity_pack, matches_waveform_checkpoints_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexRfParityPack(
		visual_electronics_vulkan::loadRfParityPack(rf_parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto samples = visual_electronics_vulkan::generateWaveformSamples(
			*presetIterator->second,
			fixture->waveformDurationNs,
			static_cast<std::size_t>(fixture->waveformSampleCount)
		);

		ASSERT_EQ(samples.size(), static_cast<std::size_t>(fixture->waveformSampleCount));

		for (const auto& checkpoint : fixture->waveformCheckpoints) {
			ASSERT_LT(static_cast<std::size_t>(checkpoint.sampleIndex), samples.size());
			for (const auto& [signalId, expectedValue] : checkpoint.expectedSignals) {
				ASSERT_TRUE(samples[static_cast<std::size_t>(checkpoint.sampleIndex)].signals.contains(signalId));
				EXPECT_NEAR(
					samples[static_cast<std::size_t>(checkpoint.sampleIndex)].signals.at(signalId),
					expectedValue,
					1e-3
				) << presetId << ":" << signalId;
			}
		}
	}
}

TEST(rf_parity_pack, matches_sweep_checkpoints_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexRfParityPack(
		visual_electronics_vulkan::loadRfParityPack(rf_parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto samples = visual_electronics_vulkan::generateSweepSamples(
			*presetIterator->second,
			static_cast<std::size_t>(fixture->sweepSampleCount)
		);

		ASSERT_EQ(samples.size(), static_cast<std::size_t>(fixture->sweepSampleCount));

		for (const auto& checkpoint : fixture->sweepCheckpoints) {
			ASSERT_LT(static_cast<std::size_t>(checkpoint.sampleIndex), samples.size());
			for (const auto& [traceId, expectedValue] : checkpoint.expectedTraces) {
				ASSERT_TRUE(samples[static_cast<std::size_t>(checkpoint.sampleIndex)].traces.contains(traceId));
				EXPECT_NEAR(
					samples[static_cast<std::size_t>(checkpoint.sampleIndex)].traces.at(traceId),
					expectedValue,
					1e-3
				) << presetId << ":" << traceId;
			}
		}
	}
}

TEST(rf_parity_pack, applies_component_overrides_and_updates_scene_labels) {
	const auto indexedParityPack = visual_electronics_vulkan::indexRfParityPack(
		visual_electronics_vulkan::loadRfParityPack(rf_parity_pack_path())
	);
	const auto* matchingPreset = indexedParityPack.presetsById.at("impedance-matching-l-network");
	const auto workingCircuit = visual_electronics_vulkan::buildWorkingCircuit(
		*matchingPreset,
		{{"zs", 62.5}, {"zl", 48.5}}
	);

	const auto sourceIterator = std::find_if(
		workingCircuit.components.begin(),
		workingCircuit.components.end(),
		[](const visual_electronics_vulkan::RfComponentSpec& component) {
			return component.id == "zs";
		}
	);
	const auto loadIterator = std::find_if(
		workingCircuit.components.begin(),
		workingCircuit.components.end(),
		[](const visual_electronics_vulkan::RfComponentSpec& component) {
			return component.id == "zl";
		}
	);
	const auto sourceLabelIterator = std::find_if(
		workingCircuit.scene.begin(),
		workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::RfScenePrimitive& primitive) {
			return primitive.componentId == "zs";
		}
	);
	const auto loadLabelIterator = std::find_if(
		workingCircuit.scene.begin(),
		workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::RfScenePrimitive& primitive) {
			return primitive.componentId == "zl";
		}
	);

	ASSERT_NE(sourceIterator, workingCircuit.components.end());
	ASSERT_NE(loadIterator, workingCircuit.components.end());
	ASSERT_NE(sourceLabelIterator, workingCircuit.scene.end());
	ASSERT_NE(loadLabelIterator, workingCircuit.scene.end());
	EXPECT_DOUBLE_EQ(sourceIterator->value, 62.5);
	EXPECT_DOUBLE_EQ(loadIterator->value, 48.5);
	EXPECT_EQ(sourceLabelIterator->label, "Zs 62.50 Ohm");
	EXPECT_EQ(loadLabelIterator->label, "Zl 48.50 Ohm");
}

TEST(mixed_signal_parity_pack, loads_phase_5_contract_from_json) {
	const auto parityPack = visual_electronics_vulkan::loadMixedSignalParityPack(mixed_signal_parity_pack_path());

	EXPECT_EQ(parityPack.formatVersion, "phase-5-mixed-signal-v1");
	EXPECT_EQ(parityPack.domain, "mixed-signal-electronics");
	EXPECT_EQ(parityPack.generatedAt, "2026-06-05T00:00:00.000Z");
	EXPECT_EQ(parityPack.presets.size(), 6U);
	EXPECT_EQ(parityPack.fixtures.size(), 6U);
}

TEST(mixed_signal_parity_pack, serializes_and_parses_phase_5_contract_roundtrip) {
	const auto parityPack = visual_electronics_vulkan::loadMixedSignalParityPack(mixed_signal_parity_pack_path());
	const auto serializedParityPack = visual_electronics_vulkan::serializeMixedSignalParityPack(parityPack);
	const auto reparsedParityPack = visual_electronics_vulkan::parseMixedSignalParityPack(serializedParityPack);

	EXPECT_EQ(reparsedParityPack.formatVersion, parityPack.formatVersion);
	EXPECT_EQ(reparsedParityPack.domain, parityPack.domain);
	EXPECT_EQ(reparsedParityPack.generatedAt, parityPack.generatedAt);
	ASSERT_EQ(reparsedParityPack.presets.size(), parityPack.presets.size());
	ASSERT_EQ(reparsedParityPack.fixtures.size(), parityPack.fixtures.size());
	EXPECT_EQ(reparsedParityPack.presets[0].id, parityPack.presets[0].id);
	EXPECT_EQ(reparsedParityPack.presets[0].waveform.signalOrder.size(), parityPack.presets[0].waveform.signalOrder.size());
	EXPECT_EQ(reparsedParityPack.fixtures[0].waveformCheckpoints[0].expectedSignals.size(), parityPack.fixtures[0].waveformCheckpoints[0].expectedSignals.size());
}

TEST(mixed_signal_parity_pack, indexes_presets_and_fixtures_by_id) {
	auto indexedParityPack = visual_electronics_vulkan::indexMixedSignalParityPack(
		visual_electronics_vulkan::loadMixedSignalParityPack(mixed_signal_parity_pack_path())
	);

	ASSERT_TRUE(indexedParityPack.presetsById.contains("comparator-threshold"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("schmitt-trigger"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("adc-sampling"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("dac-reconstruction"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("555-astable"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("simple-pll"));
	ASSERT_TRUE(indexedParityPack.fixturesByPresetId.contains("simple-pll"));

	EXPECT_EQ(indexedParityPack.fixturesByPresetId.at("simple-pll")->waveformSampleCount, 11);
	EXPECT_DOUBLE_EQ(indexedParityPack.fixturesByPresetId.at("555-astable")->waveformDurationUs, 7500.0);
	EXPECT_EQ(indexedParityPack.presetsById.at("adc-sampling")->waveform.signalOrder[0], "vin");
}

TEST(mixed_signal_parity_pack, preserves_expected_signal_maps_for_checkpoints) {
	const auto indexedParityPack = visual_electronics_vulkan::indexMixedSignalParityPack(
		visual_electronics_vulkan::loadMixedSignalParityPack(mixed_signal_parity_pack_path())
	);
	const auto* comparatorFixture = indexedParityPack.fixturesByPresetId.at("comparator-threshold");
	const auto* pllFixture = indexedParityPack.fixturesByPresetId.at("simple-pll");

	ASSERT_FALSE(comparatorFixture->waveformCheckpoints.empty());
	ASSERT_FALSE(pllFixture->waveformCheckpoints.empty());
	EXPECT_DOUBLE_EQ(comparatorFixture->waveformCheckpoints[1].expectedSignals.at("out"), 1.0);
	EXPECT_DOUBLE_EQ(pllFixture->waveformCheckpoints[2].expectedSignals.at("fvco"), 100.0);
	EXPECT_DOUBLE_EQ(pllFixture->waveformCheckpoints[0].expectedSignals.at("vctrl"), 0.2);
}

TEST(mixed_signal_parity_pack, matches_metric_fixtures_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexMixedSignalParityPack(
		visual_electronics_vulkan::loadMixedSignalParityPack(mixed_signal_parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto metrics = visual_electronics_vulkan::calculateMetrics(*presetIterator->second);
		ASSERT_EQ(metrics.size(), fixture->expectedMetrics.size());

		for (std::size_t index = 0; index < metrics.size(); ++index) {
			EXPECT_EQ(metrics[index].label, fixture->expectedMetrics[index].label);
			EXPECT_EQ(metrics[index].unit, fixture->expectedMetrics[index].unit);
			EXPECT_NEAR(metrics[index].value, fixture->expectedMetrics[index].value, 1e-6);
		}
	}
}

TEST(mixed_signal_parity_pack, matches_waveform_checkpoints_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexMixedSignalParityPack(
		visual_electronics_vulkan::loadMixedSignalParityPack(mixed_signal_parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto samples = visual_electronics_vulkan::generateWaveformSamples(
			*presetIterator->second,
			fixture->waveformDurationUs,
			static_cast<std::size_t>(fixture->waveformSampleCount)
		);

		ASSERT_EQ(samples.size(), static_cast<std::size_t>(fixture->waveformSampleCount));

		for (const auto& checkpoint : fixture->waveformCheckpoints) {
			ASSERT_LT(static_cast<std::size_t>(checkpoint.sampleIndex), samples.size());
			for (const auto& [signalId, expectedValue] : checkpoint.expectedSignals) {
				ASSERT_TRUE(samples[static_cast<std::size_t>(checkpoint.sampleIndex)].signals.contains(signalId));
				EXPECT_NEAR(
					samples[static_cast<std::size_t>(checkpoint.sampleIndex)].signals.at(signalId),
					expectedValue,
					1e-6
				) << presetId << ":" << signalId;
			}
		}
	}
}

TEST(mixed_signal_parity_pack, applies_component_overrides_and_updates_scene_labels) {
	const auto indexedParityPack = visual_electronics_vulkan::indexMixedSignalParityPack(
		visual_electronics_vulkan::loadMixedSignalParityPack(mixed_signal_parity_pack_path())
	);
	const auto* comparatorPreset = indexedParityPack.presetsById.at("comparator-threshold");
	const auto workingCircuit = visual_electronics_vulkan::buildWorkingCircuit(
		*comparatorPreset,
		{{"vin", 1.1}, {"vref", 2.8}}
	);

	const auto inputIterator = std::find_if(
		workingCircuit.components.begin(),
		workingCircuit.components.end(),
		[](const visual_electronics_vulkan::MixedSignalComponentSpec& component) {
			return component.id == "vin";
		}
	);
	const auto referenceIterator = std::find_if(
		workingCircuit.components.begin(),
		workingCircuit.components.end(),
		[](const visual_electronics_vulkan::MixedSignalComponentSpec& component) {
			return component.id == "vref";
		}
	);
	const auto referenceLabelIterator = std::find_if(
		workingCircuit.scene.begin(),
		workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::MixedSignalScenePrimitive& primitive) {
			return primitive.componentId == "vref";
		}
	);

	ASSERT_NE(inputIterator, workingCircuit.components.end());
	ASSERT_NE(referenceIterator, workingCircuit.components.end());
	ASSERT_NE(referenceLabelIterator, workingCircuit.scene.end());
	EXPECT_DOUBLE_EQ(inputIterator->value, 1.1);
	EXPECT_DOUBLE_EQ(referenceIterator->value, 2.8);
	EXPECT_EQ(referenceLabelIterator->label, "Vref 2.80 V");
	EXPECT_EQ(visual_electronics_vulkan::calculateMetrics(workingCircuit)[2].value, 0.0);
}

TEST(mixed_signal_parity_pack, rejects_fixture_referencing_unknown_preset) {
	const std::string invalidParityPack = R"json({
		"formatVersion": "phase-5-mixed-signal-v1",
		"domain": "mixed-signal-electronics",
		"generatedAt": "2026-06-05T00:00:00.000Z",
		"presets": [
			{
				"id": "comparator-threshold",
				"title": "Comparator Threshold Demo",
				"summary": "Daily mixed-signal baseline.",
				"usageFrequency": "daily",
				"analysisFocus": "threshold",
				"components": [],
				"scene": [],
				"learningGoals": [],
				"waveform": { "type": "comparator-threshold", "signalOrder": ["vin", "out"], "propagationDelayUs": 6 }
			}
		],
		"fixtures": [
			{
				"presetId": "missing-preset",
				"expectedMetrics": [],
				"waveformSampleCount": 11,
				"waveformDurationUs": 20,
				"waveformCheckpoints": [
					{ "sampleIndex": 0, "expectedSignals": { "vin": 3.2, "out": 0 } }
				]
			}
		]
	})json";

	EXPECT_THROW(
		{
			const auto parityPack = visual_electronics_vulkan::parseMixedSignalParityPack(invalidParityPack);
			(void)visual_electronics_vulkan::indexMixedSignalParityPack(parityPack);
		},
		std::invalid_argument
	);
}

TEST(analog_parity_pack, loads_phase_1_contract_from_json) {
	const auto parityPack = visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path());

	EXPECT_EQ(parityPack.formatVersion, "phase-1-analog-v1");
	EXPECT_EQ(parityPack.domain, "analog-electronics");
	EXPECT_EQ(parityPack.generatedAt, "2026-06-05T00:00:00.000Z");
	EXPECT_EQ(parityPack.presets.size(), 3U);
	EXPECT_EQ(parityPack.fixtures.size(), 3U);
}

TEST(analog_parity_pack, serializes_and_parses_phase_1_contract_roundtrip) {
	const auto parityPack = visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path());
	const auto serializedParityPack = visual_electronics_vulkan::serializeAnalogParityPack(parityPack);
	const auto reparsedParityPack = visual_electronics_vulkan::parseAnalogParityPack(serializedParityPack);

	EXPECT_EQ(reparsedParityPack.formatVersion, parityPack.formatVersion);
	EXPECT_EQ(reparsedParityPack.domain, parityPack.domain);
	EXPECT_EQ(reparsedParityPack.generatedAt, parityPack.generatedAt);
	ASSERT_EQ(reparsedParityPack.presets.size(), parityPack.presets.size());
	ASSERT_EQ(reparsedParityPack.fixtures.size(), parityPack.fixtures.size());
	EXPECT_EQ(reparsedParityPack.presets[0].id, parityPack.presets[0].id);
	EXPECT_EQ(reparsedParityPack.presets[0].components[0].id, parityPack.presets[0].components[0].id);
	EXPECT_DOUBLE_EQ(reparsedParityPack.presets[0].components[0].value, parityPack.presets[0].components[0].value);
	EXPECT_EQ(reparsedParityPack.fixtures[0].presetId, parityPack.fixtures[0].presetId);
	EXPECT_EQ(reparsedParityPack.fixtures[0].expectedMetrics.size(), parityPack.fixtures[0].expectedMetrics.size());
}

TEST(analog_parity_pack, indexes_presets_and_fixtures_by_id) {
	IndexedAnalogParityPack indexedParityPack = visual_electronics_vulkan::indexAnalogParityPack(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);

	ASSERT_TRUE(indexedParityPack.presetsById.contains("rc-low-pass"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("rl-step"));
	ASSERT_TRUE(indexedParityPack.presetsById.contains("op-amp-stage"));
	ASSERT_TRUE(indexedParityPack.fixturesByPresetId.contains("rc-low-pass"));
	ASSERT_TRUE(indexedParityPack.fixturesByPresetId.contains("rl-step"));
	ASSERT_TRUE(indexedParityPack.fixturesByPresetId.contains("op-amp-stage"));

	EXPECT_EQ(indexedParityPack.fixturesByPresetId.at("rc-low-pass")->waveformSampleCount, 32);
	EXPECT_DOUBLE_EQ(indexedParityPack.fixturesByPresetId.at("op-amp-stage")->waveformDurationMs, 10.0);
}

TEST(analog_parity_pack, rejects_fixture_referencing_unknown_preset) {
	const std::string invalidParityPack = R"json({
		"formatVersion": "phase-1-analog-v1",
		"domain": "analog-electronics",
		"generatedAt": "2026-06-05T00:00:00.000Z",
		"presets": [
			{
				"id": "rc-low-pass",
				"title": "RC Low-Pass Filter",
				"summary": "Daily analog baseline.",
				"usageFrequency": "daily",
				"analysisFocus": "transient",
				"components": [],
				"scene": [],
				"learningGoals": [],
				"waveform": { "type": "rc-step", "amplitude": 5 }
			}
		],
		"fixtures": [
			{
				"presetId": "missing-preset",
				"expectedMetrics": [],
				"waveformSampleCount": 32,
				"waveformDurationMs": 5,
				"waveformCheckpoints": []
			}
		]
	})json";

	EXPECT_THROW(
		{
			const auto parityPack = visual_electronics_vulkan::parseAnalogParityPack(invalidParityPack);
			(void)visual_electronics_vulkan::indexAnalogParityPack(parityPack);
		},
		std::invalid_argument
	);
}

TEST(analog_parity_pack, matches_metric_fixtures_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexAnalogParityPack(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto metrics = visual_electronics_vulkan::calculateMetrics(*presetIterator->second);
		ASSERT_EQ(metrics.size(), fixture->expectedMetrics.size());

		for (std::size_t index = 0; index < metrics.size(); ++index) {
			EXPECT_EQ(metrics[index].label, fixture->expectedMetrics[index].label);
			EXPECT_EQ(metrics[index].unit, fixture->expectedMetrics[index].unit);
			EXPECT_NEAR(metrics[index].value, fixture->expectedMetrics[index].value, 1e-6);
		}
	}
}

TEST(analog_parity_pack, matches_waveform_checkpoints_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexAnalogParityPack(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);

	for (const auto& [presetId, fixture] : indexedParityPack.fixturesByPresetId) {
		const auto presetIterator = indexedParityPack.presetsById.find(presetId);
		ASSERT_NE(presetIterator, indexedParityPack.presetsById.end());

		const auto samples = visual_electronics_vulkan::generateWaveformSamples(
			*presetIterator->second,
			fixture->waveformDurationMs,
			static_cast<std::size_t>(fixture->waveformSampleCount)
		);

		ASSERT_EQ(samples.size(), static_cast<std::size_t>(fixture->waveformSampleCount));

		for (const auto& checkpoint : fixture->waveformCheckpoints) {
			ASSERT_LT(static_cast<std::size_t>(checkpoint.sampleIndex), samples.size());
			EXPECT_NEAR(
				samples[static_cast<std::size_t>(checkpoint.sampleIndex)].value,
				checkpoint.expectedValue,
				1e-6
			);
		}
	}
}

TEST(analog_parity_pack, builds_deterministic_scene_geometry_for_phase_1_primitives) {
	const auto indexedParityPack = visual_electronics_vulkan::indexAnalogParityPack(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);
	const auto rcPresetIterator = indexedParityPack.presetsById.find("rc-low-pass");
	ASSERT_NE(rcPresetIterator, indexedParityPack.presetsById.end());

	const auto geometry = visual_electronics_vulkan::buildSceneGeometry(460.0, 260.0, rcPresetIterator->second->scene);

	ASSERT_GT(geometry.lineVertices.size(), 12U);
	ASSERT_GT(geometry.triangleVertices.size(), 18U);
 
	const std::array<float, 12> expectedLinePrefix{
		-0.82608694F,
		0.30769232F,
		0.49019608F,
		0.827451F,
		0.9882353F,
		1.0F,
		-0.6086956F,
		0.30769232F,
		0.49019608F,
		0.827451F,
		0.9882353F,
		1.0F
	};

	for (std::size_t index = 0; index < expectedLinePrefix.size(); index += 1) {
		EXPECT_NEAR(geometry.lineVertices[index], expectedLinePrefix[index], 1e-6);
	}
}

TEST(analog_parity_pack, emits_non_empty_line_and_triangle_geometry_for_all_phase_1_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexAnalogParityPack(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);

	for (const auto& [presetId, preset] : indexedParityPack.presetsById) {
		const auto geometry = visual_electronics_vulkan::buildSceneGeometry(460.0, 260.0, preset->scene);
		EXPECT_FALSE(geometry.lineVertices.empty()) << presetId;
		EXPECT_FALSE(geometry.triangleVertices.empty()) << presetId;
	}
}

TEST(interaction_state, creates_default_state_for_first_preset_with_phase_1_defaults) {
	const auto state = visual_electronics_vulkan::createInteractionState(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);

	EXPECT_EQ(state.activePresetId, "rc-low-pass");
	EXPECT_EQ(state.selectedComponentId, "vin");
	EXPECT_TRUE(state.componentOverrides.empty());
	EXPECT_DOUBLE_EQ(state.settings.durationMs, 18.0);
	EXPECT_EQ(state.settings.sampleCount, 160U);
}

TEST(interaction_state, applies_component_overrides_and_updates_scene_labels) {
	auto state = visual_electronics_vulkan::createInteractionState(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);
	visual_electronics_vulkan::setComponentOverride(state, "r1", 2200.0);
	visual_electronics_vulkan::setComponentOverride(state, "c1", 0.0);

	const auto snapshot = visual_electronics_vulkan::buildInteractionSnapshot(state, 460.0, 260.0);
	const auto resistorIterator = std::find_if(
		snapshot.workingCircuit.components.begin(),
		snapshot.workingCircuit.components.end(),
		[](const visual_electronics_vulkan::AnalogComponentSpec& component) {
			return component.id == "r1";
		}
	);
	const auto capacitorIterator = std::find_if(
		snapshot.workingCircuit.components.begin(),
		snapshot.workingCircuit.components.end(),
		[](const visual_electronics_vulkan::AnalogComponentSpec& component) {
			return component.id == "c1";
		}
	);
	const auto resistorLabelIterator = std::find_if(
		snapshot.workingCircuit.scene.begin(),
		snapshot.workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::AnalogScenePrimitive& primitive) {
			return primitive.componentId == "r1";
		}
	);
	const auto capacitorLabelIterator = std::find_if(
		snapshot.workingCircuit.scene.begin(),
		snapshot.workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::AnalogScenePrimitive& primitive) {
			return primitive.componentId == "c1";
		}
	);

	ASSERT_NE(resistorIterator, snapshot.workingCircuit.components.end());
	ASSERT_NE(capacitorIterator, snapshot.workingCircuit.components.end());
	ASSERT_NE(resistorLabelIterator, snapshot.workingCircuit.scene.end());
	ASSERT_NE(capacitorLabelIterator, snapshot.workingCircuit.scene.end());
	EXPECT_DOUBLE_EQ(resistorIterator->value, 2200.0);
	EXPECT_DOUBLE_EQ(capacitorIterator->value, 0.000001);
	EXPECT_EQ(resistorLabelIterator->label, "R1 2.20 kOhm");
	EXPECT_EQ(capacitorLabelIterator->label, "C1 1.00 uF");
	EXPECT_FALSE(snapshot.metrics.empty());
	EXPECT_EQ(snapshot.waveformSamples.size(), 160U);
	EXPECT_FALSE(snapshot.sceneGeometry.lineVertices.empty());
	EXPECT_FALSE(snapshot.sceneGeometry.triangleVertices.empty());
}

TEST(mixed_signal_interaction_state, creates_default_state_for_first_preset_with_phase_5_defaults) {
	const auto state = visual_electronics_vulkan::createMixedSignalInteractionState(
		visual_electronics_vulkan::loadMixedSignalParityPack(mixed_signal_parity_pack_path())
	);

	EXPECT_EQ(state.activePresetId, "comparator-threshold");
	EXPECT_EQ(state.selectedComponentId, "vin");
	EXPECT_TRUE(state.componentOverrides.empty());
	EXPECT_DOUBLE_EQ(state.settings.durationUs, 80.0);
	EXPECT_EQ(state.settings.sampleCount, 48U);
}

TEST(mixed_signal_interaction_state, applies_component_overrides_and_rebuilds_snapshot) {
	auto state = visual_electronics_vulkan::createMixedSignalInteractionState(
		visual_electronics_vulkan::loadMixedSignalParityPack(mixed_signal_parity_pack_path())
	);
	visual_electronics_vulkan::setMixedSignalComponentOverride(state, "vin", 1.1);
	visual_electronics_vulkan::setMixedSignalComponentOverride(state, "vref", 2.8);

	const auto snapshot = visual_electronics_vulkan::buildMixedSignalInteractionSnapshot(state);
	const auto inputIterator = std::find_if(
		snapshot.workingCircuit.components.begin(),
		snapshot.workingCircuit.components.end(),
		[](const visual_electronics_vulkan::MixedSignalComponentSpec& component) {
			return component.id == "vin";
		}
	);
	const auto referenceLabelIterator = std::find_if(
		snapshot.workingCircuit.scene.begin(),
		snapshot.workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::MixedSignalScenePrimitive& primitive) {
			return primitive.componentId == "vref";
		}
	);

	ASSERT_NE(inputIterator, snapshot.workingCircuit.components.end());
	ASSERT_NE(referenceLabelIterator, snapshot.workingCircuit.scene.end());
	EXPECT_DOUBLE_EQ(inputIterator->value, 1.1);
	EXPECT_EQ(referenceLabelIterator->label, "Vref 2.80 V");
	EXPECT_EQ(snapshot.metrics[2].label, "Output");
	EXPECT_DOUBLE_EQ(snapshot.metrics[2].value, 0.0);
	EXPECT_EQ(snapshot.waveformSamples.size(), 48U);
	EXPECT_DOUBLE_EQ(snapshot.waveformSamples.back().signals.at("out"), 0.0);
}

TEST(mixed_signal_interaction_state, exports_updated_preset_and_fixture_from_working_state) {
	auto state = visual_electronics_vulkan::createMixedSignalInteractionState(
		visual_electronics_vulkan::loadMixedSignalParityPack(mixed_signal_parity_pack_path()),
		"adc-sampling"
	);
	visual_electronics_vulkan::setMixedSignalComponentOverride(state, "vin", 4.4);
	visual_electronics_vulkan::setMixedSignalWaveformSettings(state, 120.0, 64U);

	const auto exportedParityPack = visual_electronics_vulkan::buildMixedSignalExportParityPack(state);
	const auto indexedExport = visual_electronics_vulkan::indexMixedSignalParityPack(exportedParityPack);
	const auto* exportedPreset = indexedExport.presetsById.at("adc-sampling");
	const auto* exportedFixture = indexedExport.fixturesByPresetId.at("adc-sampling");

	ASSERT_NE(exportedPreset, nullptr);
	ASSERT_NE(exportedFixture, nullptr);
	EXPECT_DOUBLE_EQ(exportedPreset->components[0].value, 4.4);
	EXPECT_EQ(exportedFixture->waveformSampleCount, 64);
	EXPECT_DOUBLE_EQ(exportedFixture->waveformDurationUs, 120.0);
	EXPECT_FALSE(exportedFixture->waveformCheckpoints.empty());
	EXPECT_DOUBLE_EQ(exportedFixture->expectedMetrics[1].value, 6.0);
}

TEST(interaction_state, switches_presets_and_clamps_waveform_settings) {
	auto state = visual_electronics_vulkan::createInteractionState(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);
	visual_electronics_vulkan::setComponentOverride(state, "r1", 2200.0);
	visual_electronics_vulkan::selectInteractionPreset(state, "rl-step");
	visual_electronics_vulkan::setWaveformSettings(state, 500.0, 10U);

	const auto snapshot = visual_electronics_vulkan::buildInteractionSnapshot(state, 460.0, 260.0);

	EXPECT_EQ(state.activePresetId, "rl-step");
	EXPECT_EQ(state.selectedComponentId, "vin");
	EXPECT_TRUE(state.componentOverrides.empty());
	EXPECT_DOUBLE_EQ(state.settings.durationMs, 200.0);
	EXPECT_EQ(state.settings.sampleCount, 64U);
	EXPECT_EQ(snapshot.selectedPreset.id, "rl-step");
	EXPECT_EQ(snapshot.workingCircuit.id, "rl-step");
	EXPECT_EQ(snapshot.waveformSamples.size(), 64U);
	EXPECT_FALSE(snapshot.metrics.empty());
	EXPECT_FALSE(snapshot.sceneGeometry.lineVertices.empty());
	EXPECT_FALSE(snapshot.sceneGeometry.triangleVertices.empty());
}

TEST(interaction_state, builds_export_parity_pack_with_updated_active_preset_fixture) {
	auto state = visual_electronics_vulkan::createInteractionState(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);
	visual_electronics_vulkan::setComponentOverride(state, "r1", 2200.0);
	visual_electronics_vulkan::setWaveformSettings(state, 20.0, 144U);

	const auto exportedParityPack = visual_electronics_vulkan::buildExportParityPack(state);
	const auto exportedPresetIterator = std::find_if(
		exportedParityPack.presets.begin(),
		exportedParityPack.presets.end(),
		[](const visual_electronics_vulkan::AnalogCircuitPreset& preset) {
			return preset.id == "rc-low-pass";
		}
	);
	const auto exportedFixtureIterator = std::find_if(
		exportedParityPack.fixtures.begin(),
		exportedParityPack.fixtures.end(),
		[](const visual_electronics_vulkan::AnalogParityFixture& fixture) {
			return fixture.presetId == "rc-low-pass";
		}
	);

	ASSERT_NE(exportedPresetIterator, exportedParityPack.presets.end());
	ASSERT_NE(exportedFixtureIterator, exportedParityPack.fixtures.end());
	ASSERT_GE(exportedPresetIterator->components.size(), 2U);
	EXPECT_DOUBLE_EQ(exportedPresetIterator->components[1].value, 2200.0);
	EXPECT_EQ(exportedFixtureIterator->waveformSampleCount, 144);
	EXPECT_DOUBLE_EQ(exportedFixtureIterator->waveformDurationMs, 20.0);
	EXPECT_FALSE(exportedFixtureIterator->expectedMetrics.empty());
	EXPECT_FALSE(exportedFixtureIterator->waveformCheckpoints.empty());
}

TEST(interaction_state, replaces_parity_pack_and_preserves_supported_selection_and_settings) {
	auto state = visual_electronics_vulkan::createInteractionState(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);
	visual_electronics_vulkan::selectInteractionPreset(state, "rl-step");
	visual_electronics_vulkan::selectInteractionComponent(state, "r1");
	visual_electronics_vulkan::setWaveformSettings(state, 24.0, 176U);

	auto exportedParityPack = visual_electronics_vulkan::buildExportParityPack(state);
	visual_electronics_vulkan::replaceInteractionParityPack(state, std::move(exportedParityPack));

	EXPECT_EQ(state.activePresetId, "rl-step");
	EXPECT_EQ(state.selectedComponentId, "r1");
	EXPECT_DOUBLE_EQ(state.settings.durationMs, 24.0);
	EXPECT_EQ(state.settings.sampleCount, 176U);
	EXPECT_TRUE(state.componentOverrides.empty());
}

TEST(interaction_controls, maps_keyboard_input_to_phase_3_commands) {
	EXPECT_EQ(visual_electronics_vulkan::mapInteractionKey(SDLK_LEFT), visual_electronics_vulkan::InteractionCommand::previousPreset);
	EXPECT_EQ(visual_electronics_vulkan::mapInteractionKey(SDLK_RIGHT), visual_electronics_vulkan::InteractionCommand::nextPreset);
	EXPECT_EQ(visual_electronics_vulkan::mapInteractionKey(SDLK_UP), visual_electronics_vulkan::InteractionCommand::previousComponent);
	EXPECT_EQ(visual_electronics_vulkan::mapInteractionKey(SDLK_DOWN), visual_electronics_vulkan::InteractionCommand::nextComponent);
	EXPECT_EQ(visual_electronics_vulkan::mapInteractionKey(SDLK_EQUALS), visual_electronics_vulkan::InteractionCommand::increaseSelectedComponent);
	EXPECT_EQ(visual_electronics_vulkan::mapInteractionKey(SDLK_SEMICOLON), visual_electronics_vulkan::InteractionCommand::decreaseSweepSampleCount);
	EXPECT_EQ(visual_electronics_vulkan::mapInteractionKey(SDLK_QUOTE), visual_electronics_vulkan::InteractionCommand::increaseSweepSampleCount);
	EXPECT_EQ(visual_electronics_vulkan::mapInteractionKey(SDLK_s), visual_electronics_vulkan::InteractionCommand::saveParityPack);
	EXPECT_EQ(visual_electronics_vulkan::mapInteractionKey(SDLK_l), visual_electronics_vulkan::InteractionCommand::loadSavedParityPack);
	EXPECT_EQ(visual_electronics_vulkan::mapInteractionKey(SDLK_r), visual_electronics_vulkan::InteractionCommand::reloadSourceParityPack);
	EXPECT_EQ(visual_electronics_vulkan::mapInteractionKey(SDLK_UNKNOWN), visual_electronics_vulkan::InteractionCommand::none);
}

TEST(interaction_controls, cycles_presets_components_and_updates_selected_component_overrides) {
	auto state = visual_electronics_vulkan::createInteractionState(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applyInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextPreset
	));
	EXPECT_EQ(state.activePresetId, "rl-step");
	EXPECT_EQ(state.selectedComponentId, "vin");

	EXPECT_TRUE(visual_electronics_vulkan::applyInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextComponent
	));
	EXPECT_EQ(state.selectedComponentId, "r1");

	const auto selectedComponentBefore = visual_electronics_vulkan::getSelectedInteractionComponent(state);
	EXPECT_TRUE(visual_electronics_vulkan::applyInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseSelectedComponent
	));
	ASSERT_TRUE(state.componentOverrides.contains("r1"));
	EXPECT_DOUBLE_EQ(state.componentOverrides.at("r1"), selectedComponentBefore.value * 1.1);

	EXPECT_TRUE(visual_electronics_vulkan::applyInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::previousPreset
	));
	EXPECT_EQ(state.activePresetId, "rc-low-pass");
	EXPECT_EQ(state.selectedComponentId, "vin");
	EXPECT_TRUE(state.componentOverrides.empty());
}

TEST(interaction_controls, adjusts_waveform_settings_and_builds_controls_summary) {
	auto state = visual_electronics_vulkan::createInteractionState(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applyInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseDuration
	));
	EXPECT_TRUE(visual_electronics_vulkan::applyInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::decreaseSampleCount
	));
	EXPECT_DOUBLE_EQ(state.settings.durationMs, 20.0);
	EXPECT_EQ(state.settings.sampleCount, 144U);

	const auto summary = visual_electronics_vulkan::buildInteractionControlsSummary(state);
	EXPECT_NE(summary.find("Preset rc-low-pass"), std::string::npos);
	EXPECT_NE(summary.find("Duration 20"), std::string::npos);
	EXPECT_NE(summary.find("Samples 144"), std::string::npos);
	EXPECT_NE(summary.find("Left/Right preset"), std::string::npos);
	EXPECT_NE(summary.find("S save"), std::string::npos);

	const auto snapshot = visual_electronics_vulkan::buildInteractionSnapshot(state, 460.0, 260.0);
	const auto runtimeStatus = visual_electronics_vulkan::buildInteractionRuntimeStatus(state, snapshot);
	EXPECT_NE(runtimeStatus.find("Preset rc-low-pass"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Component Vin"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Duration 20.000 ms"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Samples 144"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Metrics"), std::string::npos);
}

TEST(mixed_signal_interaction_controls, cycles_presets_components_and_updates_selected_component_overrides) {
	auto state = visual_electronics_vulkan::createMixedSignalInteractionState(
		visual_electronics_vulkan::loadMixedSignalParityPack(mixed_signal_parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applyMixedSignalInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextPreset
	));
	EXPECT_EQ(state.activePresetId, "schmitt-trigger");
	EXPECT_EQ(state.selectedComponentId, "vin");

	EXPECT_TRUE(visual_electronics_vulkan::applyMixedSignalInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextComponent
	));
	EXPECT_EQ(state.selectedComponentId, "vlow");

	const auto selectedComponentBefore = visual_electronics_vulkan::getSelectedMixedSignalInteractionComponent(state);
	EXPECT_TRUE(visual_electronics_vulkan::applyMixedSignalInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseSelectedComponent
	));
	ASSERT_TRUE(state.componentOverrides.contains("vlow"));
	EXPECT_DOUBLE_EQ(state.componentOverrides.at("vlow"), selectedComponentBefore.value + 0.2);

	EXPECT_TRUE(visual_electronics_vulkan::applyMixedSignalInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::previousPreset
	));
	EXPECT_EQ(state.activePresetId, "comparator-threshold");
	EXPECT_EQ(state.selectedComponentId, "vin");
	EXPECT_TRUE(state.componentOverrides.empty());
}

TEST(mixed_signal_interaction_controls, adjusts_waveform_settings_and_builds_controls_summary) {
	auto state = visual_electronics_vulkan::createMixedSignalInteractionState(
		visual_electronics_vulkan::loadMixedSignalParityPack(mixed_signal_parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applyMixedSignalInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseDuration
	));
	EXPECT_TRUE(visual_electronics_vulkan::applyMixedSignalInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::decreaseSampleCount
	));
	EXPECT_DOUBLE_EQ(state.settings.durationUs, 90.0);
	EXPECT_EQ(state.settings.sampleCount, 40U);

	const auto summary = visual_electronics_vulkan::buildMixedSignalInteractionControlsSummary(state);
	EXPECT_NE(summary.find("Preset comparator-threshold"), std::string::npos);
	EXPECT_NE(summary.find("Duration 90"), std::string::npos);
	EXPECT_NE(summary.find("Samples 40"), std::string::npos);
	EXPECT_NE(summary.find("Left/Right preset"), std::string::npos);

	const auto snapshot = visual_electronics_vulkan::buildMixedSignalInteractionSnapshot(state);
	const auto runtimeStatus = visual_electronics_vulkan::buildMixedSignalInteractionRuntimeStatus(state, snapshot);
	EXPECT_NE(runtimeStatus.find("Preset comparator-threshold"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Component Vin"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Duration 90.000 us"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Samples 40"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Metrics"), std::string::npos);
}

TEST(rf_interaction_state, creates_default_state_for_first_preset_with_phase_8_defaults) {
	const auto state = visual_electronics_vulkan::createRfInteractionState(
		visual_electronics_vulkan::loadRfParityPack(rf_parity_pack_path())
	);

	EXPECT_EQ(state.activePresetId, "impedance-matching-l-network");
	EXPECT_EQ(state.selectedComponentId, "zs");
	EXPECT_TRUE(state.componentOverrides.empty());
	EXPECT_DOUBLE_EQ(state.settings.durationNs, 12.0);
	EXPECT_EQ(state.settings.waveformSampleCount, 48U);
	EXPECT_EQ(state.settings.sweepSampleCount, 41U);
}

TEST(rf_interaction_state, applies_component_overrides_and_rebuilds_snapshot) {
	auto state = visual_electronics_vulkan::createRfInteractionState(
		visual_electronics_vulkan::loadRfParityPack(rf_parity_pack_path())
	);
	visual_electronics_vulkan::setRfComponentOverride(state, "zs", 62.5);
	visual_electronics_vulkan::setRfComponentOverride(state, "zl", 48.5);

	const auto snapshot = visual_electronics_vulkan::buildRfInteractionSnapshot(state);
	const auto sourceIterator = std::find_if(
		snapshot.workingCircuit.components.begin(),
		snapshot.workingCircuit.components.end(),
		[](const visual_electronics_vulkan::RfComponentSpec& component) {
			return component.id == "zs";
		}
	);
	const auto sourceLabelIterator = std::find_if(
		snapshot.workingCircuit.scene.begin(),
		snapshot.workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::RfScenePrimitive& primitive) {
			return primitive.componentId == "zs";
		}
	);

	ASSERT_NE(sourceIterator, snapshot.workingCircuit.components.end());
	ASSERT_NE(sourceLabelIterator, snapshot.workingCircuit.scene.end());
	EXPECT_DOUBLE_EQ(sourceIterator->value, 62.5);
	EXPECT_EQ(sourceLabelIterator->label, "Zs 62.50 Ohm");
	EXPECT_EQ(snapshot.metrics[0].label, "Source Impedance");
	EXPECT_EQ(snapshot.waveformSamples.size(), 48U);
	EXPECT_EQ(snapshot.sweepSamples.size(), 41U);
	EXPECT_DOUBLE_EQ(snapshot.waveformSamples.front().signals.at("incident"), 1.0);
}

TEST(rf_interaction_state, exports_updated_preset_and_fixture_from_working_state) {
	auto state = visual_electronics_vulkan::createRfInteractionState(
		visual_electronics_vulkan::loadRfParityPack(rf_parity_pack_path()),
		"rf-band-pass-filter"
	);
	visual_electronics_vulkan::setRfComponentOverride(state, "bw", 96.0);
	visual_electronics_vulkan::setRfAnalysisSettings(state, 18.0, 64U, 33U);

	const auto exportedParityPack = visual_electronics_vulkan::buildRfExportParityPack(state);
	const auto indexedExport = visual_electronics_vulkan::indexRfParityPack(exportedParityPack);
	const auto* exportedPreset = indexedExport.presetsById.at("rf-band-pass-filter");
	const auto* exportedFixture = indexedExport.fixturesByPresetId.at("rf-band-pass-filter");

	ASSERT_NE(exportedPreset, nullptr);
	ASSERT_NE(exportedFixture, nullptr);
	EXPECT_DOUBLE_EQ(exportedPreset->components[1].value, 96.0);
	EXPECT_EQ(exportedFixture->waveformSampleCount, 64);
	EXPECT_DOUBLE_EQ(exportedFixture->waveformDurationNs, 18.0);
	EXPECT_EQ(exportedFixture->sweepSampleCount, 33);
	EXPECT_FALSE(exportedFixture->waveformCheckpoints.empty());
	EXPECT_FALSE(exportedFixture->sweepCheckpoints.empty());
	EXPECT_DOUBLE_EQ(exportedFixture->expectedMetrics[1].value, 96.0);
}

TEST(rf_interaction_controls, cycles_presets_components_and_updates_selected_component_overrides) {
	auto state = visual_electronics_vulkan::createRfInteractionState(
		visual_electronics_vulkan::loadRfParityPack(rf_parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applyRfInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextPreset
	));
	EXPECT_EQ(state.activePresetId, "rf-band-pass-filter");
	EXPECT_EQ(state.selectedComponentId, "fc");

	EXPECT_TRUE(visual_electronics_vulkan::applyRfInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextComponent
	));
	EXPECT_EQ(state.selectedComponentId, "bw");

	const auto selectedComponentBefore = visual_electronics_vulkan::getSelectedRfInteractionComponent(state);
	EXPECT_TRUE(visual_electronics_vulkan::applyRfInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseSelectedComponent
	));
	ASSERT_TRUE(state.componentOverrides.contains("bw"));
	EXPECT_DOUBLE_EQ(state.componentOverrides.at("bw"), selectedComponentBefore.value * 1.05);

	EXPECT_TRUE(visual_electronics_vulkan::applyRfInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::previousPreset
	));
	EXPECT_EQ(state.activePresetId, "impedance-matching-l-network");
	EXPECT_EQ(state.selectedComponentId, "zs");
	EXPECT_TRUE(state.componentOverrides.empty());
}

TEST(rf_interaction_controls, adjusts_analysis_settings_and_builds_controls_summary) {
	auto state = visual_electronics_vulkan::createRfInteractionState(
		visual_electronics_vulkan::loadRfParityPack(rf_parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applyRfInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseDuration
	));
	EXPECT_TRUE(visual_electronics_vulkan::applyRfInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::decreaseSampleCount
	));
	EXPECT_TRUE(visual_electronics_vulkan::applyRfInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::decreaseSweepSampleCount
	));
	EXPECT_DOUBLE_EQ(state.settings.durationNs, 14.0);
	EXPECT_EQ(state.settings.waveformSampleCount, 40U);
	EXPECT_EQ(state.settings.sweepSampleCount, 37U);

	const auto summary = visual_electronics_vulkan::buildRfInteractionControlsSummary(state);
	EXPECT_NE(summary.find("Preset impedance-matching-l-network"), std::string::npos);
	EXPECT_NE(summary.find("Duration 14"), std::string::npos);
	EXPECT_NE(summary.find("Waveform Samples 40"), std::string::npos);
	EXPECT_NE(summary.find("Sweep Samples 37"), std::string::npos);
	EXPECT_NE(summary.find(";/' sweep samples"), std::string::npos);

	const auto snapshot = visual_electronics_vulkan::buildRfInteractionSnapshot(state);
	const auto runtimeStatus = visual_electronics_vulkan::buildRfInteractionRuntimeStatus(state, snapshot);
	EXPECT_NE(runtimeStatus.find("Preset impedance-matching-l-network"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Component Zs"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Duration 14.000 ns"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Waveform Samples 40"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Sweep Samples 37"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Metrics"), std::string::npos);
}

TEST(power_interaction_state, creates_default_state_for_first_preset_with_phase_10_defaults) {
	const auto state = visual_electronics_vulkan::createPowerInteractionState(
		visual_electronics_vulkan::loadPowerParityPack(power_parity_pack_path())
	);

	EXPECT_EQ(state.activePresetId, "buck-converter-basics");
	EXPECT_EQ(state.selectedComponentId, "vin");
	EXPECT_TRUE(state.componentOverrides.empty());
	EXPECT_DOUBLE_EQ(state.settings.durationUs, 10.0);
	EXPECT_EQ(state.settings.sampleCount, 48U);
}

TEST(battery_interaction_state, creates_default_state_for_first_preset_with_phase_12_defaults) {
	const auto state = visual_electronics_vulkan::createBatteryInteractionState(
		visual_electronics_vulkan::loadBatteryParityPack(battery_parity_pack_path())
	);

	EXPECT_EQ(state.activePresetId, "cell-monitoring-baseline");
	EXPECT_EQ(state.selectedComponentId, "cell1");
	EXPECT_TRUE(state.componentOverrides.empty());
	EXPECT_DOUBLE_EQ(state.settings.durationMs, 40.0);
	EXPECT_EQ(state.settings.sampleCount, 48U);
}

TEST(battery_interaction_state, applies_component_overrides_and_rebuilds_snapshot) {
	auto state = visual_electronics_vulkan::createBatteryInteractionState(
		visual_electronics_vulkan::loadBatteryParityPack(battery_parity_pack_path())
	);
	visual_electronics_vulkan::setBatteryComponentOverride(state, "cell1", 4.02);
	visual_electronics_vulkan::setBatteryComponentOverride(state, "packCurrent", 21.0);

	const auto snapshot = visual_electronics_vulkan::buildBatteryInteractionSnapshot(state);
	const auto cellIterator = std::find_if(
		snapshot.workingCircuit.components.begin(),
		snapshot.workingCircuit.components.end(),
		[](const visual_electronics_vulkan::BatteryComponentSpec& component) {
			return component.id == "cell1";
		}
	);
	const auto labelIterator = std::find_if(
		snapshot.workingCircuit.scene.begin(),
		snapshot.workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::BatteryScenePrimitive& primitive) {
			return primitive.componentId == "cell1";
		}
	);

	ASSERT_NE(cellIterator, snapshot.workingCircuit.components.end());
	ASSERT_NE(labelIterator, snapshot.workingCircuit.scene.end());
	EXPECT_DOUBLE_EQ(cellIterator->value, 4.02);
	EXPECT_EQ(labelIterator->label, "Cell 1 4.02 V");
	EXPECT_EQ(snapshot.metrics[0].label, "Pack Voltage");
	EXPECT_EQ(snapshot.waveformSamples.size(), 48U);
	EXPECT_NEAR(snapshot.waveformSamples.front().signals.at("cellMax"), 4.02, 1e-6);
}

TEST(battery_interaction_state, exports_updated_preset_and_fixture_from_working_state) {
	auto state = visual_electronics_vulkan::createBatteryInteractionState(
		visual_electronics_vulkan::loadBatteryParityPack(battery_parity_pack_path()),
		"soc-estimation-drive-cycle"
	);
	visual_electronics_vulkan::setBatteryComponentOverride(state, "driveCurrent", 45.0);
	visual_electronics_vulkan::setBatteryWaveformSettings(state, 90000.0, 64U);

	const auto exportedParityPack = visual_electronics_vulkan::buildBatteryExportParityPack(state);
	const auto indexedExport = visual_electronics_vulkan::indexBatteryParityPack(exportedParityPack);
	const auto* exportedPreset = indexedExport.presetsById.at("soc-estimation-drive-cycle");
	const auto* exportedFixture = indexedExport.fixturesByPresetId.at("soc-estimation-drive-cycle");

	ASSERT_NE(exportedPreset, nullptr);
	ASSERT_NE(exportedFixture, nullptr);
	EXPECT_DOUBLE_EQ(exportedPreset->components[1].value, 45.0);
	EXPECT_EQ(exportedFixture->waveformSampleCount, 64);
	EXPECT_DOUBLE_EQ(exportedFixture->waveformDurationMs, 90000.0);
	EXPECT_FALSE(exportedFixture->waveformCheckpoints.empty());
	EXPECT_DOUBLE_EQ(exportedFixture->expectedMetrics[2].value, 1.239);
}

TEST(battery_interaction_controls, cycles_presets_components_and_updates_selected_component_overrides) {
	auto state = visual_electronics_vulkan::createBatteryInteractionState(
		visual_electronics_vulkan::loadBatteryParityPack(battery_parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applyBatteryInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextPreset
	));
	EXPECT_EQ(state.activePresetId, "passive-balancing-pack");
	EXPECT_EQ(state.selectedComponentId, "cellHigh");

	EXPECT_TRUE(visual_electronics_vulkan::applyBatteryInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextComponent
	));
	EXPECT_EQ(state.selectedComponentId, "cellLow");

	const auto selectedComponentBefore = visual_electronics_vulkan::getSelectedBatteryInteractionComponent(state);
	EXPECT_TRUE(visual_electronics_vulkan::applyBatteryInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseSelectedComponent
	));
	ASSERT_TRUE(state.componentOverrides.contains("cellLow"));
	EXPECT_DOUBLE_EQ(state.componentOverrides.at("cellLow"), selectedComponentBefore.value + 0.05);

	EXPECT_TRUE(visual_electronics_vulkan::applyBatteryInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::previousPreset
	));
	EXPECT_EQ(state.activePresetId, "cell-monitoring-baseline");
	EXPECT_EQ(state.selectedComponentId, "cell1");
	EXPECT_TRUE(state.componentOverrides.empty());
}

TEST(battery_interaction_controls, adjusts_waveform_settings_and_builds_controls_summary) {
	auto state = visual_electronics_vulkan::createBatteryInteractionState(
		visual_electronics_vulkan::loadBatteryParityPack(battery_parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applyBatteryInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseDuration
	));
	EXPECT_TRUE(visual_electronics_vulkan::applyBatteryInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::decreaseSampleCount
	));
	EXPECT_DOUBLE_EQ(state.settings.durationMs, 50.0);
	EXPECT_EQ(state.settings.sampleCount, 40U);

	const auto summary = visual_electronics_vulkan::buildBatteryInteractionControlsSummary(state);
	EXPECT_NE(summary.find("Preset cell-monitoring-baseline"), std::string::npos);
	EXPECT_NE(summary.find("Duration 50"), std::string::npos);
	EXPECT_NE(summary.find("Samples 40"), std::string::npos);

	const auto snapshot = visual_electronics_vulkan::buildBatteryInteractionSnapshot(state);
	const auto runtimeStatus = visual_electronics_vulkan::buildBatteryInteractionRuntimeStatus(state, snapshot);
	EXPECT_NE(runtimeStatus.find("Preset cell-monitoring-baseline"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Component Cell 1"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Duration 50.000 ms"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Samples 40"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Metrics"), std::string::npos);
}

TEST(power_interaction_state, applies_component_overrides_and_rebuilds_snapshot) {
	auto state = visual_electronics_vulkan::createPowerInteractionState(
		visual_electronics_vulkan::loadPowerParityPack(power_parity_pack_path())
	);
	visual_electronics_vulkan::setPowerComponentOverride(state, "vin", 28.5);
	visual_electronics_vulkan::setPowerComponentOverride(state, "load", 4.2);

	const auto snapshot = visual_electronics_vulkan::buildPowerInteractionSnapshot(state);
	const auto sourceIterator = std::find_if(
		snapshot.workingCircuit.components.begin(),
		snapshot.workingCircuit.components.end(),
		[](const visual_electronics_vulkan::PowerComponentSpec& component) {
			return component.id == "vin";
		}
	);
	const auto sourceLabelIterator = std::find_if(
		snapshot.workingCircuit.scene.begin(),
		snapshot.workingCircuit.scene.end(),
		[](const visual_electronics_vulkan::PowerScenePrimitive& primitive) {
			return primitive.componentId == "vin";
		}
	);

	ASSERT_NE(sourceIterator, snapshot.workingCircuit.components.end());
	ASSERT_NE(sourceLabelIterator, snapshot.workingCircuit.scene.end());
	EXPECT_DOUBLE_EQ(sourceIterator->value, 28.5);
	EXPECT_EQ(sourceLabelIterator->label, "Vin 28.50 V");
	EXPECT_EQ(snapshot.metrics[0].label, "Output Voltage");
	EXPECT_EQ(snapshot.waveformSamples.size(), 48U);
	EXPECT_DOUBLE_EQ(snapshot.waveformSamples.front().signals.at("gate"), 1.0);
}

TEST(power_interaction_state, exports_updated_preset_and_fixture_from_working_state) {
	auto state = visual_electronics_vulkan::createPowerInteractionState(
		visual_electronics_vulkan::loadPowerParityPack(power_parity_pack_path()),
		"boost-converter-basics"
	);
	visual_electronics_vulkan::setPowerComponentOverride(state, "load", 18.0);
	visual_electronics_vulkan::setPowerWaveformSettings(state, 12.0, 64U);

	const auto exportedParityPack = visual_electronics_vulkan::buildPowerExportParityPack(state);
	const auto indexedExport = visual_electronics_vulkan::indexPowerParityPack(exportedParityPack);
	const auto* exportedPreset = indexedExport.presetsById.at("boost-converter-basics");
	const auto* exportedFixture = indexedExport.fixturesByPresetId.at("boost-converter-basics");

	ASSERT_NE(exportedPreset, nullptr);
	ASSERT_NE(exportedFixture, nullptr);
	EXPECT_DOUBLE_EQ(exportedPreset->components[4].value, 18.0);
	EXPECT_EQ(exportedFixture->waveformSampleCount, 64);
	EXPECT_DOUBLE_EQ(exportedFixture->waveformDurationUs, 12.0);
	EXPECT_FALSE(exportedFixture->waveformCheckpoints.empty());
	EXPECT_DOUBLE_EQ(exportedFixture->expectedMetrics[1].value, 1.481);
}

TEST(power_interaction_controls, cycles_presets_components_and_updates_selected_component_overrides) {
	auto state = visual_electronics_vulkan::createPowerInteractionState(
		visual_electronics_vulkan::loadPowerParityPack(power_parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applyPowerInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextPreset
	));
	EXPECT_EQ(state.activePresetId, "boost-converter-basics");
	EXPECT_EQ(state.selectedComponentId, "vin");

	EXPECT_TRUE(visual_electronics_vulkan::applyPowerInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::nextComponent
	));
	EXPECT_EQ(state.selectedComponentId, "duty");

	const auto selectedComponentBefore = visual_electronics_vulkan::getSelectedPowerInteractionComponent(state);
	EXPECT_TRUE(visual_electronics_vulkan::applyPowerInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseSelectedComponent
	));
	ASSERT_TRUE(state.componentOverrides.contains("duty"));
	EXPECT_DOUBLE_EQ(state.componentOverrides.at("duty"), selectedComponentBefore.value + 2.0);

	EXPECT_TRUE(visual_electronics_vulkan::applyPowerInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::previousPreset
	));
	EXPECT_EQ(state.activePresetId, "buck-converter-basics");
	EXPECT_EQ(state.selectedComponentId, "vin");
	EXPECT_TRUE(state.componentOverrides.empty());
}

TEST(power_interaction_controls, adjusts_waveform_settings_and_builds_controls_summary) {
	auto state = visual_electronics_vulkan::createPowerInteractionState(
		visual_electronics_vulkan::loadPowerParityPack(power_parity_pack_path())
	);

	EXPECT_TRUE(visual_electronics_vulkan::applyPowerInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::increaseDuration
	));
	EXPECT_TRUE(visual_electronics_vulkan::applyPowerInteractionCommand(
		state,
		visual_electronics_vulkan::InteractionCommand::decreaseSampleCount
	));
	EXPECT_DOUBLE_EQ(state.settings.durationUs, 20.0);
	EXPECT_EQ(state.settings.sampleCount, 40U);

	const auto summary = visual_electronics_vulkan::buildPowerInteractionControlsSummary(state);
	EXPECT_NE(summary.find("Preset buck-converter-basics"), std::string::npos);
	EXPECT_NE(summary.find("Duration 20"), std::string::npos);
	EXPECT_NE(summary.find("Samples 40"), std::string::npos);

	const auto snapshot = visual_electronics_vulkan::buildPowerInteractionSnapshot(state);
	const auto runtimeStatus = visual_electronics_vulkan::buildPowerInteractionRuntimeStatus(state, snapshot);
	EXPECT_NE(runtimeStatus.find("Preset buck-converter-basics"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Component Vin"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Duration 20.000 us"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Samples 40"), std::string::npos);
	EXPECT_NE(runtimeStatus.find("Metrics"), std::string::npos);
}

TEST(interaction_state, rejects_unknown_preset_selection) {
	auto state = visual_electronics_vulkan::createInteractionState(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);

	EXPECT_THROW(
		visual_electronics_vulkan::selectInteractionPreset(state, "missing-preset"),
		std::invalid_argument
	);
	EXPECT_THROW(
		visual_electronics_vulkan::createInteractionState(
			visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path()),
			"missing-preset"
		),
		std::invalid_argument
	);
}

TEST(vulkan_bootstrap, prefers_srgb_surface_format_mailbox_present_mode_and_triple_buffering_when_available) {
	const std::vector<VkSurfaceFormatKHR> formats{
		VkSurfaceFormatKHR{VK_FORMAT_R8G8B8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR},
		VkSurfaceFormatKHR{VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR}
	};
	const std::vector<VkPresentModeKHR> presentModes{
		VK_PRESENT_MODE_FIFO_KHR,
		VK_PRESENT_MODE_MAILBOX_KHR
	};
	const VkSurfaceCapabilitiesKHR capabilities{
		.minImageCount = 2,
		.maxImageCount = 4,
		.currentExtent = VkExtent2D{UINT32_MAX, UINT32_MAX},
		.minImageExtent = VkExtent2D{320, 240},
		.maxImageExtent = VkExtent2D{1920, 1080},
	};

	const auto selectedFormat = visual_electronics_vulkan::chooseSwapchainSurfaceFormat(formats);
	const auto selectedPresentMode = visual_electronics_vulkan::chooseSwapchainPresentMode(presentModes);
	const auto selectedExtent = visual_electronics_vulkan::chooseSwapchainExtent(capabilities, 1280, 720);
	const auto selectedImageCount = visual_electronics_vulkan::chooseSwapchainImageCount(capabilities);

	EXPECT_EQ(selectedFormat.format, VK_FORMAT_B8G8R8A8_SRGB);
	EXPECT_EQ(selectedFormat.colorSpace, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR);
	EXPECT_EQ(selectedPresentMode, VK_PRESENT_MODE_MAILBOX_KHR);
	EXPECT_EQ(selectedExtent.width, 1280U);
	EXPECT_EQ(selectedExtent.height, 720U);
	EXPECT_EQ(selectedImageCount, 3U);
}

TEST(vulkan_bootstrap, falls_back_to_fifo_and_clamps_extent_when_surface_controls_choices) {
	const std::vector<VkSurfaceFormatKHR> formats{
		VkSurfaceFormatKHR{VK_FORMAT_R8G8B8A8_UNORM, VK_COLOR_SPACE_DISPLAY_P3_NONLINEAR_EXT}
	};
	const std::vector<VkPresentModeKHR> presentModes{
		VK_PRESENT_MODE_FIFO_KHR,
		VK_PRESENT_MODE_IMMEDIATE_KHR
	};
	const VkSurfaceCapabilitiesKHR fixedExtentCapabilities{
		.minImageCount = 1,
		.maxImageCount = 2,
		.currentExtent = VkExtent2D{1024, 768},
		.minImageExtent = VkExtent2D{640, 480},
		.maxImageExtent = VkExtent2D{1600, 1200},
	};
	const VkSurfaceCapabilitiesKHR clampedExtentCapabilities{
		.minImageCount = 2,
		.maxImageCount = 2,
		.currentExtent = VkExtent2D{UINT32_MAX, UINT32_MAX},
		.minImageExtent = VkExtent2D{640, 480},
		.maxImageExtent = VkExtent2D{1600, 1200},
	};

	const auto selectedFormat = visual_electronics_vulkan::chooseSwapchainSurfaceFormat(formats);
	const auto selectedPresentMode = visual_electronics_vulkan::chooseSwapchainPresentMode(presentModes);
	const auto fixedExtent = visual_electronics_vulkan::chooseSwapchainExtent(fixedExtentCapabilities, 800, 600);
	const auto clampedExtent = visual_electronics_vulkan::chooseSwapchainExtent(clampedExtentCapabilities, 4000, 3000);
	const auto selectedImageCount = visual_electronics_vulkan::chooseSwapchainImageCount(clampedExtentCapabilities);

	EXPECT_EQ(selectedFormat.format, VK_FORMAT_R8G8B8A8_UNORM);
	EXPECT_EQ(selectedPresentMode, VK_PRESENT_MODE_FIFO_KHR);
	EXPECT_EQ(fixedExtent.width, 1024U);
	EXPECT_EQ(fixedExtent.height, 768U);
	EXPECT_EQ(clampedExtent.width, 1600U);
	EXPECT_EQ(clampedExtent.height, 1200U);
	EXPECT_EQ(selectedImageCount, 2U);
}

TEST(vulkan_bootstrap, builds_phase_20_export_pack_path_next_to_source_pack) {
	const auto namedSource = std::filesystem::path("/tmp/phase-19-pcb-design-parity-pack.json");
	const auto extensionlessSource = std::filesystem::path("/tmp/phase-19-pcb-design-parity-pack");

	EXPECT_EQ(
		visual_electronics_vulkan::buildExportParityPackPath(namedSource),
		std::filesystem::path("/tmp/phase-19-pcb-design-parity-pack.phase-20-export.json")
	);
	EXPECT_EQ(
		visual_electronics_vulkan::buildExportParityPackPath(extensionlessSource),
		std::filesystem::path("/tmp/phase-19-pcb-design-parity-pack.phase-20-export.json")
	);
}

TEST(vulkan_bootstrap, defaults_to_phase_20_pcb_parity_pack_path) {
	EXPECT_EQ(
		visual_electronics_vulkan::defaultBootstrapParityPackPath(),
		pcb_design_parity_pack_path()
	);
}

TEST(vulkan_bootstrap, builds_phase_20_success_message_for_visible_and_headless_paths) {
	auto state = visual_electronics_vulkan::createPcbInteractionState(
		visual_electronics_vulkan::loadPcbDesignParityPack(pcb_design_parity_pack_path())
	);
	const auto controlsSummary = visual_electronics_vulkan::buildPcbInteractionControlsSummary(state);
	const auto visibleMessage = visual_electronics_vulkan::buildBootstrapSuccessMessage(true, controlsSummary);
	const auto headlessMessage = visual_electronics_vulkan::buildBootstrapSuccessMessage(false, controlsSummary);

	EXPECT_NE(visibleMessage.find("SDL2 and Vulkan bootstrap created scene pipelines and continues presenting scene frames in the desktop window."), std::string::npos);
	EXPECT_NE(visibleMessage.find(controlsSummary), std::string::npos);
	EXPECT_EQ(headlessMessage, "SDL2 and Vulkan bootstrap created scene pipelines and presented one scene frame.");
}

TEST(pcb_scene_mesh, overlays_waveform_panel_into_scene_draw_plan) {
	const auto indexedParityPack = visual_electronics_vulkan::indexPcbDesignParityPack(
		visual_electronics_vulkan::loadPcbDesignParityPack(pcb_design_parity_pack_path())
	);
	const auto* preset = indexedParityPack.presetsById.at("differential-pair-impedance");
	const auto samples = visual_electronics_vulkan::generatePcbDesignWaveformSamples(*preset, 6000.0, 9U);

	const auto sceneDrawPlan = visual_electronics_vulkan::buildSceneDrawPlan(
		1280.0,
		720.0,
		preset->scene,
		preset->waveform,
		samples
	);

	EXPECT_GT(sceneDrawPlan.linePass.vertexCount, 0U);
	EXPECT_GT(sceneDrawPlan.trianglePass.vertexCount, 0U);
	EXPECT_GT(sceneDrawPlan.linePass.vertexBytes.size(), 0U);
	EXPECT_GT(sceneDrawPlan.trianglePass.vertexBytes.size(), 0U);
}

TEST(control_scene_mesh, overlays_waveform_panel_into_scene_draw_plan) {
	const auto indexedParityPack = visual_electronics_vulkan::indexControlSystemsParityPack(
		visual_electronics_vulkan::loadControlSystemsParityPack(control_parity_pack_path())
	);
	const auto* preset = indexedParityPack.presetsById.at("pi-speed-tracking");
	const auto samples = visual_electronics_vulkan::generateWaveformSamples(*preset, 6000.0, 48U);

	const auto sceneDrawPlan = visual_electronics_vulkan::buildSceneDrawPlan(
		1280.0,
		720.0,
		preset->scene,
		preset->waveform,
		samples
	);

	EXPECT_GT(sceneDrawPlan.linePass.vertexCount, 0U);
	EXPECT_GT(sceneDrawPlan.trianglePass.vertexCount, 0U);
	EXPECT_GT(sceneDrawPlan.linePass.vertexBytes.size(), 0U);
	EXPECT_GT(sceneDrawPlan.trianglePass.vertexBytes.size(), 0U);
}

TEST(scene_mesh, converts_phase_1_geometry_to_typed_vertices_for_pipeline_consumption) {
	const auto indexedParityPack = visual_electronics_vulkan::indexAnalogParityPack(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);
	const auto rcPresetIterator = indexedParityPack.presetsById.find("rc-low-pass");
	ASSERT_NE(rcPresetIterator, indexedParityPack.presetsById.end());

	const auto sceneMesh = visual_electronics_vulkan::buildSceneMesh(460.0, 260.0, rcPresetIterator->second->scene);

	ASSERT_FALSE(sceneMesh.lineVertices.empty());
	ASSERT_FALSE(sceneMesh.triangleVertices.empty());
	EXPECT_EQ(sceneMesh.lineVertexFloatCount, sceneMesh.lineVertices.size() * 6U);
	EXPECT_EQ(sceneMesh.triangleVertexFloatCount, sceneMesh.triangleVertices.size() * 6U);
	EXPECT_EQ(sceneMesh.lineVertices.front().positionX, -0.82608694F);
	EXPECT_EQ(sceneMesh.lineVertices.front().positionY, 0.30769232F);
	EXPECT_EQ(sceneMesh.lineVertices.front().red, 0.49019608F);
	EXPECT_EQ(sceneMesh.lineVertices.front().green, 0.827451F);
	EXPECT_EQ(sceneMesh.lineVertices.front().blue, 0.9882353F);
	EXPECT_EQ(sceneMesh.lineVertices.front().alpha, 1.0F);
}

TEST(scene_mesh, exposes_stable_vulkan_vertex_layout_metadata) {
	const auto bindingDescription = visual_electronics_vulkan::createSceneVertexBindingDescription();
	const auto attributeDescriptions = visual_electronics_vulkan::createSceneVertexAttributeDescriptions();

	EXPECT_EQ(bindingDescription.binding, 0U);
	EXPECT_EQ(bindingDescription.stride, sizeof(visual_electronics_vulkan::SceneVertex));
	EXPECT_EQ(bindingDescription.inputRate, VK_VERTEX_INPUT_RATE_VERTEX);
	ASSERT_EQ(attributeDescriptions.size(), 2U);
	EXPECT_EQ(attributeDescriptions[0].location, 0U);
	EXPECT_EQ(attributeDescriptions[0].binding, 0U);
	EXPECT_EQ(attributeDescriptions[0].format, VK_FORMAT_R32G32_SFLOAT);
	EXPECT_EQ(attributeDescriptions[0].offset, 0U);
	EXPECT_EQ(attributeDescriptions[1].location, 1U);
	EXPECT_EQ(attributeDescriptions[1].binding, 0U);
	EXPECT_EQ(attributeDescriptions[1].format, VK_FORMAT_R32G32B32A32_SFLOAT);
	EXPECT_EQ(attributeDescriptions[1].offset, sizeof(float) * 2U);
}

TEST(scene_mesh, builds_draw_plan_with_stable_topology_and_upload_sizes) {
	const auto indexedParityPack = visual_electronics_vulkan::indexAnalogParityPack(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);
	const auto rcPresetIterator = indexedParityPack.presetsById.find("rc-low-pass");
	ASSERT_NE(rcPresetIterator, indexedParityPack.presetsById.end());

	const auto sceneMesh = visual_electronics_vulkan::buildSceneMesh(460.0, 260.0, rcPresetIterator->second->scene);
	const auto drawPlan = visual_electronics_vulkan::buildSceneDrawPlan(sceneMesh);

	EXPECT_EQ(drawPlan.linePass.kind, visual_electronics_vulkan::SceneDrawPassKind::line);
	EXPECT_EQ(drawPlan.linePass.topology, VK_PRIMITIVE_TOPOLOGY_LINE_LIST);
	EXPECT_EQ(drawPlan.linePass.vertexCount, sceneMesh.lineVertices.size());
	EXPECT_EQ(drawPlan.linePass.vertexStride, sizeof(visual_electronics_vulkan::SceneVertex));
	EXPECT_EQ(drawPlan.linePass.vertexBytes.size(), sceneMesh.lineVertices.size() * sizeof(visual_electronics_vulkan::SceneVertex));

	EXPECT_EQ(drawPlan.trianglePass.kind, visual_electronics_vulkan::SceneDrawPassKind::triangle);
	EXPECT_EQ(drawPlan.trianglePass.topology, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
	EXPECT_EQ(drawPlan.trianglePass.vertexCount, sceneMesh.triangleVertices.size());
	EXPECT_EQ(drawPlan.trianglePass.vertexStride, sizeof(visual_electronics_vulkan::SceneVertex));
	EXPECT_EQ(drawPlan.trianglePass.vertexBytes.size(), sceneMesh.triangleVertices.size() * sizeof(visual_electronics_vulkan::SceneVertex));

	visual_electronics_vulkan::SceneVertex firstLineVertex{};
	std::memcpy(&firstLineVertex, drawPlan.linePass.vertexBytes.data(), sizeof(firstLineVertex));
	EXPECT_EQ(firstLineVertex.positionX, sceneMesh.lineVertices.front().positionX);
	EXPECT_EQ(firstLineVertex.positionY, sceneMesh.lineVertices.front().positionY);
	EXPECT_EQ(firstLineVertex.red, sceneMesh.lineVertices.front().red);
	EXPECT_EQ(firstLineVertex.green, sceneMesh.lineVertices.front().green);
	EXPECT_EQ(firstLineVertex.blue, sceneMesh.lineVertices.front().blue);
	EXPECT_EQ(firstLineVertex.alpha, sceneMesh.lineVertices.front().alpha);
}

TEST(mixed_signal_scene_mesh, converts_phase_5_geometry_to_typed_vertices_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexMixedSignalParityPack(
		visual_electronics_vulkan::loadMixedSignalParityPack(mixed_signal_parity_pack_path())
	);

	for (const auto& [presetId, preset] : indexedParityPack.presetsById) {
		const auto sceneMesh = visual_electronics_vulkan::buildSceneMesh(460.0, 260.0, preset->scene);

		EXPECT_FALSE(sceneMesh.lineVertices.empty()) << presetId;
		EXPECT_FALSE(sceneMesh.triangleVertices.empty()) << presetId;
		EXPECT_EQ(sceneMesh.lineVertexFloatCount, sceneMesh.lineVertices.size() * 6U) << presetId;
		EXPECT_EQ(sceneMesh.triangleVertexFloatCount, sceneMesh.triangleVertices.size() * 6U) << presetId;
	}
}

TEST(mixed_signal_scene_mesh, builds_draw_plan_for_phase_5_geometry) {
	const auto indexedParityPack = visual_electronics_vulkan::indexMixedSignalParityPack(
		visual_electronics_vulkan::loadMixedSignalParityPack(mixed_signal_parity_pack_path())
	);
	const auto* pllPreset = indexedParityPack.presetsById.at("simple-pll");
	const auto drawPlan = visual_electronics_vulkan::buildSceneDrawPlan(460.0, 260.0, pllPreset->scene);

	EXPECT_EQ(drawPlan.linePass.kind, visual_electronics_vulkan::SceneDrawPassKind::line);
	EXPECT_EQ(drawPlan.linePass.topology, VK_PRIMITIVE_TOPOLOGY_LINE_LIST);
	EXPECT_GT(drawPlan.linePass.vertexCount, 0U);
	EXPECT_EQ(drawPlan.trianglePass.kind, visual_electronics_vulkan::SceneDrawPassKind::triangle);
	EXPECT_EQ(drawPlan.trianglePass.topology, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
	EXPECT_GT(drawPlan.trianglePass.vertexCount, 0U);
	EXPECT_EQ(drawPlan.linePass.vertexBytes.size(), drawPlan.linePass.vertexCount * sizeof(visual_electronics_vulkan::SceneVertex));
	EXPECT_EQ(drawPlan.trianglePass.vertexBytes.size(), drawPlan.trianglePass.vertexCount * sizeof(visual_electronics_vulkan::SceneVertex));
}

TEST(mixed_signal_scene_mesh, overlays_waveform_panel_into_scene_draw_plan) {
	const auto indexedParityPack = visual_electronics_vulkan::indexMixedSignalParityPack(
		visual_electronics_vulkan::loadMixedSignalParityPack(mixed_signal_parity_pack_path())
	);
	const auto* pllPreset = indexedParityPack.presetsById.at("simple-pll");
	const auto samples = visual_electronics_vulkan::generateWaveformSamples(*pllPreset, 120.0, 64U);
	const auto baseMesh = visual_electronics_vulkan::buildSceneMesh(460.0, 260.0, pllPreset->scene);
	const auto overlayMesh = visual_electronics_vulkan::buildSceneMesh(
		460.0,
		260.0,
		pllPreset->scene,
		pllPreset->waveform,
		samples
	);

	EXPECT_GT(overlayMesh.lineVertices.size(), baseMesh.lineVertices.size());
	EXPECT_GT(overlayMesh.triangleVertices.size(), baseMesh.triangleVertices.size());

	const auto drawPlan = visual_electronics_vulkan::buildSceneDrawPlan(
		460.0,
		260.0,
		pllPreset->scene,
		pllPreset->waveform,
		samples
	);
	EXPECT_GT(drawPlan.linePass.vertexCount, 0U);
	EXPECT_GT(drawPlan.trianglePass.vertexCount, 0U);
	EXPECT_EQ(drawPlan.linePass.vertexBytes.size(), drawPlan.linePass.vertexCount * sizeof(visual_electronics_vulkan::SceneVertex));
	EXPECT_EQ(drawPlan.trianglePass.vertexBytes.size(), drawPlan.trianglePass.vertexCount * sizeof(visual_electronics_vulkan::SceneVertex));
}

TEST(rf_scene_mesh, converts_phase_8_geometry_to_typed_vertices_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexRfParityPack(
		visual_electronics_vulkan::loadRfParityPack(rf_parity_pack_path())
	);

	for (const auto& [presetId, preset] : indexedParityPack.presetsById) {
		const auto sceneMesh = visual_electronics_vulkan::buildSceneMesh(460.0, 260.0, preset->scene);

		EXPECT_FALSE(sceneMesh.lineVertices.empty()) << presetId;
		EXPECT_FALSE(sceneMesh.triangleVertices.empty()) << presetId;
		EXPECT_EQ(sceneMesh.lineVertexFloatCount, sceneMesh.lineVertices.size() * 6U) << presetId;
		EXPECT_EQ(sceneMesh.triangleVertexFloatCount, sceneMesh.triangleVertices.size() * 6U) << presetId;
	}
}

TEST(rf_scene_mesh, builds_draw_plan_for_phase_8_geometry) {
	const auto indexedParityPack = visual_electronics_vulkan::indexRfParityPack(
		visual_electronics_vulkan::loadRfParityPack(rf_parity_pack_path())
	);
	const auto* antennaPreset = indexedParityPack.presetsById.at("antenna-match-basics");
	const auto drawPlan = visual_electronics_vulkan::buildSceneDrawPlan(460.0, 260.0, antennaPreset->scene);

	EXPECT_EQ(drawPlan.linePass.kind, visual_electronics_vulkan::SceneDrawPassKind::line);
	EXPECT_EQ(drawPlan.linePass.topology, VK_PRIMITIVE_TOPOLOGY_LINE_LIST);
	EXPECT_GT(drawPlan.linePass.vertexCount, 0U);
	EXPECT_EQ(drawPlan.trianglePass.kind, visual_electronics_vulkan::SceneDrawPassKind::triangle);
	EXPECT_EQ(drawPlan.trianglePass.topology, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
	EXPECT_GT(drawPlan.trianglePass.vertexCount, 0U);
	EXPECT_EQ(drawPlan.linePass.vertexBytes.size(), drawPlan.linePass.vertexCount * sizeof(visual_electronics_vulkan::SceneVertex));
	EXPECT_EQ(drawPlan.trianglePass.vertexBytes.size(), drawPlan.trianglePass.vertexCount * sizeof(visual_electronics_vulkan::SceneVertex));
}

TEST(power_scene_mesh, converts_phase_10_geometry_to_typed_vertices_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexPowerParityPack(
		visual_electronics_vulkan::loadPowerParityPack(power_parity_pack_path())
	);

	for (const auto& [presetId, preset] : indexedParityPack.presetsById) {
		const auto sceneMesh = visual_electronics_vulkan::buildSceneMesh(460.0, 260.0, preset->scene);

		EXPECT_FALSE(sceneMesh.lineVertices.empty()) << presetId;
		EXPECT_FALSE(sceneMesh.triangleVertices.empty()) << presetId;
		EXPECT_EQ(sceneMesh.lineVertexFloatCount, sceneMesh.lineVertices.size() * 6U) << presetId;
		EXPECT_EQ(sceneMesh.triangleVertexFloatCount, sceneMesh.triangleVertices.size() * 6U) << presetId;
	}
}

TEST(battery_scene_mesh, converts_phase_12_geometry_to_typed_vertices_for_all_presets) {
	const auto indexedParityPack = visual_electronics_vulkan::indexBatteryParityPack(
		visual_electronics_vulkan::loadBatteryParityPack(battery_parity_pack_path())
	);

	for (const auto& [presetId, preset] : indexedParityPack.presetsById) {
		const auto sceneMesh = visual_electronics_vulkan::buildSceneMesh(460.0, 260.0, preset->scene);

		EXPECT_FALSE(sceneMesh.lineVertices.empty()) << presetId;
		EXPECT_FALSE(sceneMesh.triangleVertices.empty()) << presetId;
		EXPECT_EQ(sceneMesh.lineVertexFloatCount, sceneMesh.lineVertices.size() * 6U) << presetId;
		EXPECT_EQ(sceneMesh.triangleVertexFloatCount, sceneMesh.triangleVertices.size() * 6U) << presetId;
	}
}

TEST(battery_scene_mesh, builds_draw_plan_for_phase_12_geometry) {
	const auto indexedParityPack = visual_electronics_vulkan::indexBatteryParityPack(
		visual_electronics_vulkan::loadBatteryParityPack(battery_parity_pack_path())
	);
	const auto* preset = indexedParityPack.presetsById.at("pack-protection-trip");
	const auto drawPlan = visual_electronics_vulkan::buildSceneDrawPlan(460.0, 260.0, preset->scene);

	EXPECT_EQ(drawPlan.linePass.kind, visual_electronics_vulkan::SceneDrawPassKind::line);
	EXPECT_EQ(drawPlan.linePass.topology, VK_PRIMITIVE_TOPOLOGY_LINE_LIST);
	EXPECT_GT(drawPlan.linePass.vertexCount, 0U);
	EXPECT_EQ(drawPlan.trianglePass.kind, visual_electronics_vulkan::SceneDrawPassKind::triangle);
	EXPECT_EQ(drawPlan.trianglePass.topology, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
	EXPECT_GT(drawPlan.trianglePass.vertexCount, 0U);
	EXPECT_EQ(drawPlan.linePass.vertexBytes.size(), drawPlan.linePass.vertexCount * sizeof(visual_electronics_vulkan::SceneVertex));
	EXPECT_EQ(drawPlan.trianglePass.vertexBytes.size(), drawPlan.trianglePass.vertexCount * sizeof(visual_electronics_vulkan::SceneVertex));
}

TEST(battery_scene_mesh, overlays_waveform_panel_into_scene_draw_plan) {
	const auto indexedParityPack = visual_electronics_vulkan::indexBatteryParityPack(
		visual_electronics_vulkan::loadBatteryParityPack(battery_parity_pack_path())
	);
	const auto* preset = indexedParityPack.presetsById.at("thermal-derating-charge");
	const auto samples = visual_electronics_vulkan::generateWaveformSamples(*preset, 120000.0, 64U);
	const auto baseMesh = visual_electronics_vulkan::buildSceneMesh(460.0, 260.0, preset->scene);
	const auto overlayMesh = visual_electronics_vulkan::buildSceneMesh(
		460.0,
		260.0,
		preset->scene,
		preset->waveform,
		samples
	);

	EXPECT_GT(overlayMesh.lineVertices.size(), baseMesh.lineVertices.size());
	EXPECT_GT(overlayMesh.triangleVertices.size(), baseMesh.triangleVertices.size());

	const auto drawPlan = visual_electronics_vulkan::buildSceneDrawPlan(
		460.0,
		260.0,
		preset->scene,
		preset->waveform,
		samples
	);
	EXPECT_GT(drawPlan.linePass.vertexCount, 0U);
	EXPECT_GT(drawPlan.trianglePass.vertexCount, 0U);
	EXPECT_EQ(drawPlan.linePass.vertexBytes.size(), drawPlan.linePass.vertexCount * sizeof(visual_electronics_vulkan::SceneVertex));
	EXPECT_EQ(drawPlan.trianglePass.vertexBytes.size(), drawPlan.trianglePass.vertexCount * sizeof(visual_electronics_vulkan::SceneVertex));
}

TEST(power_scene_mesh, builds_draw_plan_for_phase_10_geometry) {
	const auto indexedParityPack = visual_electronics_vulkan::indexPowerParityPack(
		visual_electronics_vulkan::loadPowerParityPack(power_parity_pack_path())
	);
	const auto* preset = indexedParityPack.presetsById.at("single-phase-inverter");
	const auto drawPlan = visual_electronics_vulkan::buildSceneDrawPlan(460.0, 260.0, preset->scene);

	EXPECT_EQ(drawPlan.linePass.kind, visual_electronics_vulkan::SceneDrawPassKind::line);
	EXPECT_EQ(drawPlan.linePass.topology, VK_PRIMITIVE_TOPOLOGY_LINE_LIST);
	EXPECT_GT(drawPlan.linePass.vertexCount, 0U);
	EXPECT_EQ(drawPlan.trianglePass.kind, visual_electronics_vulkan::SceneDrawPassKind::triangle);
	EXPECT_EQ(drawPlan.trianglePass.topology, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
	EXPECT_GT(drawPlan.trianglePass.vertexCount, 0U);
	EXPECT_EQ(drawPlan.linePass.vertexBytes.size(), drawPlan.linePass.vertexCount * sizeof(visual_electronics_vulkan::SceneVertex));
	EXPECT_EQ(drawPlan.trianglePass.vertexBytes.size(), drawPlan.trianglePass.vertexCount * sizeof(visual_electronics_vulkan::SceneVertex));
}

TEST(power_scene_mesh, overlays_waveform_panel_into_scene_draw_plan) {
	const auto indexedParityPack = visual_electronics_vulkan::indexPowerParityPack(
		visual_electronics_vulkan::loadPowerParityPack(power_parity_pack_path())
	);
	const auto* preset = indexedParityPack.presetsById.at("single-phase-inverter");
	const auto samples = visual_electronics_vulkan::generateWaveformSamples(*preset, 12.0, 64U);
	const auto baseMesh = visual_electronics_vulkan::buildSceneMesh(460.0, 260.0, preset->scene);
	const auto overlayMesh = visual_electronics_vulkan::buildSceneMesh(
		460.0,
		260.0,
		preset->scene,
		preset->waveform,
		samples
	);

	EXPECT_GT(overlayMesh.lineVertices.size(), baseMesh.lineVertices.size());
	EXPECT_GT(overlayMesh.triangleVertices.size(), baseMesh.triangleVertices.size());

	const auto drawPlan = visual_electronics_vulkan::buildSceneDrawPlan(
		460.0,
		260.0,
		preset->scene,
		preset->waveform,
		samples
	);
	EXPECT_GT(drawPlan.linePass.vertexCount, 0U);
	EXPECT_GT(drawPlan.trianglePass.vertexCount, 0U);
	EXPECT_EQ(drawPlan.linePass.vertexBytes.size(), drawPlan.linePass.vertexCount * sizeof(visual_electronics_vulkan::SceneVertex));
	EXPECT_EQ(drawPlan.trianglePass.vertexBytes.size(), drawPlan.trianglePass.vertexCount * sizeof(visual_electronics_vulkan::SceneVertex));
}

TEST(scene_pipeline, exposes_stable_shader_stage_specs) {
	const auto shaderStages = visual_electronics_vulkan::createSceneShaderStageSpecs();

	ASSERT_EQ(shaderStages.size(), 2U);
	EXPECT_EQ(shaderStages[0].stage, VK_SHADER_STAGE_VERTEX_BIT);
	EXPECT_EQ(shaderStages[0].entryPoint, "main");
	EXPECT_EQ(shaderStages[0].debugName, "scene_vertex");
	EXPECT_EQ(shaderStages[1].stage, VK_SHADER_STAGE_FRAGMENT_BIT);
	EXPECT_EQ(shaderStages[1].entryPoint, "main");
	EXPECT_EQ(shaderStages[1].debugName, "scene_fragment");
}

TEST(scene_pipeline, builds_pipeline_plan_for_line_and_triangle_scene_passes) {
	const auto indexedParityPack = visual_electronics_vulkan::indexAnalogParityPack(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);
	const auto rcPresetIterator = indexedParityPack.presetsById.find("rc-low-pass");
	ASSERT_NE(rcPresetIterator, indexedParityPack.presetsById.end());

	const auto drawPlan = visual_electronics_vulkan::buildSceneDrawPlan(460.0, 260.0, rcPresetIterator->second->scene);
	const auto pipelinePlan = visual_electronics_vulkan::buildScenePipelinePlan(
		drawPlan,
		VkExtent2D{1280, 720},
		VK_FORMAT_B8G8R8A8_SRGB
	);

	EXPECT_EQ(pipelinePlan.viewportExtent.width, 1280U);
	EXPECT_EQ(pipelinePlan.viewportExtent.height, 720U);
	EXPECT_EQ(pipelinePlan.colorFormat, VK_FORMAT_B8G8R8A8_SRGB);
	ASSERT_EQ(pipelinePlan.dynamicStates.size(), 2U);
	EXPECT_EQ(pipelinePlan.dynamicStates[0], VK_DYNAMIC_STATE_VIEWPORT);
	EXPECT_EQ(pipelinePlan.dynamicStates[1], VK_DYNAMIC_STATE_SCISSOR);

	EXPECT_EQ(pipelinePlan.linePass.kind, visual_electronics_vulkan::SceneDrawPassKind::line);
	EXPECT_EQ(pipelinePlan.linePass.topology, VK_PRIMITIVE_TOPOLOGY_LINE_LIST);
	EXPECT_EQ(pipelinePlan.linePass.vertexCount, drawPlan.linePass.vertexCount);
	EXPECT_EQ(pipelinePlan.linePass.vertexStride, drawPlan.linePass.vertexStride);
	EXPECT_EQ(pipelinePlan.linePass.lineWidth, 2.0F);
	EXPECT_FALSE(pipelinePlan.linePass.alphaBlendingEnabled);

	EXPECT_EQ(pipelinePlan.trianglePass.kind, visual_electronics_vulkan::SceneDrawPassKind::triangle);
	EXPECT_EQ(pipelinePlan.trianglePass.topology, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
	EXPECT_EQ(pipelinePlan.trianglePass.vertexCount, drawPlan.trianglePass.vertexCount);
	EXPECT_EQ(pipelinePlan.trianglePass.vertexStride, drawPlan.trianglePass.vertexStride);
	EXPECT_EQ(pipelinePlan.trianglePass.lineWidth, 1.0F);
	EXPECT_TRUE(pipelinePlan.trianglePass.alphaBlendingEnabled);
	EXPECT_EQ(pipelinePlan.trianglePass.shaderStages[0].stage, VK_SHADER_STAGE_VERTEX_BIT);
	EXPECT_EQ(pipelinePlan.trianglePass.shaderStages[1].stage, VK_SHADER_STAGE_FRAGMENT_BIT);
}

TEST(scene_program, builds_stable_glsl_shader_program_from_pipeline_plan) {
	const auto indexedParityPack = visual_electronics_vulkan::indexAnalogParityPack(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);
	const auto rcPresetIterator = indexedParityPack.presetsById.find("rc-low-pass");
	ASSERT_NE(rcPresetIterator, indexedParityPack.presetsById.end());

	const auto drawPlan = visual_electronics_vulkan::buildSceneDrawPlan(460.0, 260.0, rcPresetIterator->second->scene);
	const auto pipelinePlan = visual_electronics_vulkan::buildScenePipelinePlan(
		drawPlan,
		VkExtent2D{1280, 720},
		VK_FORMAT_B8G8R8A8_SRGB
	);
	const auto shaderProgram = visual_electronics_vulkan::buildSceneShaderProgramSpec(pipelinePlan);

	ASSERT_EQ(shaderProgram.modules.size(), 2U);
	EXPECT_EQ(shaderProgram.modules[0].stage.stage, VK_SHADER_STAGE_VERTEX_BIT);
	EXPECT_EQ(shaderProgram.modules[0].language, visual_electronics_vulkan::SceneShaderLanguage::glsl450);
	EXPECT_EQ(shaderProgram.modules[0].stage.entryPoint, "main");
	EXPECT_EQ(shaderProgram.modules[0].sourcePath.filename().string(), "scene.vert");
	EXPECT_EQ(shaderProgram.modules[0].compiledPath.filename().string(), "scene.vert.spv");
	EXPECT_NE(shaderProgram.modules[0].sourceText.find("layout(location = 0) in vec2 inPosition;"), std::string::npos);
	EXPECT_NE(shaderProgram.modules[0].sourceText.find("layout(location = 1) in vec4 inColor;"), std::string::npos);
	EXPECT_NE(shaderProgram.modules[0].sourceText.find("gl_Position = vec4(inPosition, 0.0, 1.0);"), std::string::npos);
	ASSERT_FALSE(shaderProgram.modules[0].spirvWords.empty());
	EXPECT_EQ(shaderProgram.modules[0].spirvWords.front(), 0x07230203U);

	EXPECT_EQ(shaderProgram.modules[1].stage.stage, VK_SHADER_STAGE_FRAGMENT_BIT);
	EXPECT_EQ(shaderProgram.modules[1].language, visual_electronics_vulkan::SceneShaderLanguage::glsl450);
	EXPECT_EQ(shaderProgram.modules[1].stage.entryPoint, "main");
	EXPECT_EQ(shaderProgram.modules[1].sourcePath.filename().string(), "scene.frag");
	EXPECT_EQ(shaderProgram.modules[1].compiledPath.filename().string(), "scene.frag.spv");
	EXPECT_NE(shaderProgram.modules[1].sourceText.find("layout(location = 0) in vec4 fragColor;"), std::string::npos);
	EXPECT_NE(shaderProgram.modules[1].sourceText.find("layout(location = 0) out vec4 outColor;"), std::string::npos);
	EXPECT_NE(shaderProgram.modules[1].sourceText.find("outColor = fragColor;"), std::string::npos);
	ASSERT_FALSE(shaderProgram.modules[1].spirvWords.empty());
	EXPECT_EQ(shaderProgram.modules[1].spirvWords.front(), 0x07230203U);
	EXPECT_EQ(shaderProgram.viewportExtent.width, pipelinePlan.viewportExtent.width);
	EXPECT_EQ(shaderProgram.viewportExtent.height, pipelinePlan.viewportExtent.height);
	EXPECT_EQ(shaderProgram.colorFormat, pipelinePlan.colorFormat);
}

TEST(scene_upload, builds_stable_vertex_buffer_upload_plan_for_line_and_triangle_passes) {
	const auto indexedParityPack = visual_electronics_vulkan::indexAnalogParityPack(
		visual_electronics_vulkan::loadAnalogParityPack(parity_pack_path())
	);
	const auto rcPresetIterator = indexedParityPack.presetsById.find("rc-low-pass");
	ASSERT_NE(rcPresetIterator, indexedParityPack.presetsById.end());

	const auto drawPlan = visual_electronics_vulkan::buildSceneDrawPlan(460.0, 260.0, rcPresetIterator->second->scene);
	const auto uploadPlan = visual_electronics_vulkan::buildSceneBufferUploadPlan(drawPlan);

	EXPECT_EQ(uploadPlan.targetBufferUsage, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT);
	EXPECT_EQ(uploadPlan.stagingBufferUsage, VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
	EXPECT_EQ(uploadPlan.totalByteSize, drawPlan.linePass.vertexBytes.size() + drawPlan.trianglePass.vertexBytes.size());

	EXPECT_EQ(uploadPlan.lineRegion.kind, visual_electronics_vulkan::SceneDrawPassKind::line);
	EXPECT_EQ(uploadPlan.lineRegion.byteOffset, 0U);
	EXPECT_EQ(uploadPlan.lineRegion.byteSize, drawPlan.linePass.vertexBytes.size());
	EXPECT_EQ(uploadPlan.lineRegion.vertexCount, drawPlan.linePass.vertexCount);
	EXPECT_EQ(uploadPlan.lineRegion.vertexStride, drawPlan.linePass.vertexStride);

	EXPECT_EQ(uploadPlan.triangleRegion.kind, visual_electronics_vulkan::SceneDrawPassKind::triangle);
	EXPECT_EQ(uploadPlan.triangleRegion.byteOffset, drawPlan.linePass.vertexBytes.size());
	EXPECT_EQ(uploadPlan.triangleRegion.byteSize, drawPlan.trianglePass.vertexBytes.size());
	EXPECT_EQ(uploadPlan.triangleRegion.vertexCount, drawPlan.trianglePass.vertexCount);
	EXPECT_EQ(uploadPlan.triangleRegion.vertexStride, drawPlan.trianglePass.vertexStride);

	ASSERT_EQ(uploadPlan.stagingBytes.size(), uploadPlan.totalByteSize);
	EXPECT_TRUE(std::equal(
		drawPlan.linePass.vertexBytes.begin(),
		drawPlan.linePass.vertexBytes.end(),
		uploadPlan.stagingBytes.begin()
	));
	EXPECT_TRUE(std::equal(
		drawPlan.trianglePass.vertexBytes.begin(),
		drawPlan.trianglePass.vertexBytes.end(),
		uploadPlan.stagingBytes.begin() + static_cast<std::ptrdiff_t>(uploadPlan.triangleRegion.byteOffset)
	));
}

TEST(vulkan_bootstrap, resolves_required_extensions_and_creates_instance_when_runtime_is_available) {
	const auto probe = visual_electronics_vulkan::probeVulkanBootstrap();

	if (
		!probe.sdlInitialized ||
		!probe.windowCreated ||
		!probe.extensionsResolved ||
		!probe.instanceCreated ||
		!probe.surfaceCreated ||
		!probe.physicalDeviceSelected ||
		!probe.graphicsQueueFamilyFound ||
		!probe.presentQueueFamilyFound ||
		!probe.logicalDeviceCreated ||
		!probe.swapchainSupportQueried ||
		!probe.swapchainSelectionResolved ||
		!probe.swapchainCreated ||
		!probe.swapchainImageViewsCreated ||
		!probe.renderPassCreated ||
		!probe.framebuffersCreated ||
		!probe.commandPoolCreated ||
		!probe.commandBuffersAllocated ||
		!probe.commandBuffersRecorded ||
		!probe.synchronizationObjectsCreated ||
		!probe.queuesRetrieved ||
		!probe.frameAcquired ||
		!probe.frameSubmitted ||
		!probe.framePresented ||
		!probe.shaderModulesCreated ||
		!probe.pipelineLayoutCreated ||
		!probe.graphicsPipelinesCreated ||
		!probe.vertexBuffersCreated
	) {
		GTEST_SKIP() << probe.message;
	}

	EXPECT_FALSE(probe.requiredExtensions.empty());
	EXPECT_TRUE(probe.instanceCreated);
	EXPECT_TRUE(probe.surfaceCreated);
	EXPECT_TRUE(probe.physicalDeviceSelected);
	EXPECT_TRUE(probe.graphicsQueueFamilyFound);
	EXPECT_TRUE(probe.presentQueueFamilyFound);
	EXPECT_TRUE(probe.logicalDeviceCreated);
	EXPECT_TRUE(probe.swapchainSupportQueried);
	EXPECT_TRUE(probe.swapchainSelectionResolved);
	EXPECT_TRUE(probe.swapchainCreated);
	EXPECT_TRUE(probe.swapchainImageViewsCreated);
	EXPECT_TRUE(probe.renderPassCreated);
	EXPECT_TRUE(probe.framebuffersCreated);
	EXPECT_TRUE(probe.commandPoolCreated);
	EXPECT_TRUE(probe.commandBuffersAllocated);
	EXPECT_TRUE(probe.commandBuffersRecorded);
	EXPECT_TRUE(probe.synchronizationObjectsCreated);
	EXPECT_TRUE(probe.queuesRetrieved);
	EXPECT_TRUE(probe.frameAcquired);
	EXPECT_TRUE(probe.frameSubmitted);
	EXPECT_TRUE(probe.framePresented);
	EXPECT_TRUE(probe.shaderModulesCreated);
	EXPECT_TRUE(probe.pipelineLayoutCreated);
	EXPECT_TRUE(probe.graphicsPipelinesCreated);
	EXPECT_TRUE(probe.vertexBuffersCreated);
	EXPECT_FALSE(probe.physicalDeviceName.empty());
	EXPECT_GE(probe.graphicsQueueFamilyIndex, 0);
	EXPECT_GE(probe.presentQueueFamilyIndex, 0);
	EXPECT_GT(probe.swapchainFormatCount, 0U);
	EXPECT_GT(probe.presentModeCount, 0U);
	EXPECT_GT(probe.swapchainImageCount, 0U);
	EXPECT_GT(probe.swapchainExtentWidth, 0U);
	EXPECT_GT(probe.swapchainExtentHeight, 0U);
	EXPECT_EQ(probe.swapchainImageViewCount, probe.swapchainImageCount);
	EXPECT_EQ(probe.framebufferCount, probe.swapchainImageViewCount);
	EXPECT_EQ(probe.commandBufferCount, probe.framebufferCount);
	EXPECT_LT(probe.presentedImageIndex, probe.swapchainImageCount);
	EXPECT_EQ(probe.shaderModuleCount, 2U);
	EXPECT_EQ(probe.graphicsPipelineCount, 2U);
	EXPECT_EQ(probe.vertexBufferCount, 2U);
}
