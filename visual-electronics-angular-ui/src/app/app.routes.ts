import { Routes } from "@angular/router"

export const routes: Routes = [
  {
    path: "",
    pathMatch: "full",
    redirectTo: "analog-electronics",
  },
  {
    path: "analog-electronics",
    loadComponent: () =>
      import("./features/analog-electronics/analog-electronics.page").then(
        (module) => module.AnalogElectronicsPage,
      ),
    title: "Visual Electronics | Analog Electronics",
  },
  {
    path: "digital-electronics",
    loadComponent: () =>
      import("./features/digital-electronics/digital-electronics.page").then(
        (module) => module.DigitalElectronicsPage,
      ),
    title: "Visual Electronics | Digital Electronics",
  },
  {
    path: "mixed-signal-electronics",
    loadComponent: () =>
      import("./features/mixed-signal-electronics/mixed-signal-electronics.page").then(
        (module) => module.MixedSignalElectronicsPage,
      ),
    title: "Visual Electronics | Mixed-Signal Electronics",
  },
  {
    path: "rf-microwave",
    loadComponent: () =>
      import("./features/rf-microwave/rf-microwave.page").then((module) => module.RfMicrowavePage),
    title: "Visual Electronics | RF & Microwave",
  },
  {
    path: "power-electronics",
    loadComponent: () =>
      import("./features/power-electronics/power-electronics.page").then(
        (module) => module.PowerElectronicsPage,
      ),
    title: "Visual Electronics | Power Electronics",
  },
  {
    path: "battery-management",
    loadComponent: () =>
      import("./features/battery-management/battery-management.page").then(
        (module) => module.BatteryManagementPage,
      ),
    title: "Visual Electronics | Battery Management Systems",
  },
  {
    path: "control-systems",
    loadComponent: () =>
      import("./features/control-systems/control-systems.page").then(
        (module) => module.ControlSystemsPage,
      ),
    title: "Visual Electronics | Control Systems",
  },
  {
    path: "semiconductor-microelectronics",
    loadComponent: () =>
      import("./features/semiconductor-microelectronics/semiconductor-microelectronics.page").then(
        (module) => module.SemiconductorMicroelectronicsPage,
      ),
    title: "Visual Electronics | Semiconductor Microelectronics",
  },
  {
    path: "optoelectronics-photonics",
    loadComponent: () =>
      import("./features/optoelectronics-photonics/optoelectronics-photonics.page").then(
        (module) => module.OptoelectronicsPhotonicsPage,
      ),
    title: "Visual Electronics | Optoelectronics & Photonics",
  },
  {
    path: "pcb-design",
    loadComponent: () =>
      import("./features/pcb-design/pcb-design.page").then((module) => module.PcbDesignPage),
    title: "Visual Electronics | PCB Design",
  },
  {
    path: "**",
    redirectTo: "analog-electronics",
  },
]
