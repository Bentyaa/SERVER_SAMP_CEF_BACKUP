// Metadata diambil dari blips.json (Cfx.re Game References).
export const BLIP_MAPPING = Object.freeze({
  gov: { id: 475, name: "radar_office", src: "/game-references/blips/radar_office.png" },
  sapd: { id: 60, name: "radar_police_station", src: "/game-references/blips/radar_police_station.png" },
  ems: { id: 61, name: "radar_hospital", src: "/game-references/blips/radar_hospital.png" },
  airport: { id: 138, name: "radar_airport", src: "/game-references/blips/radar_airport.png" },
  bank: { id: 272, name: "radar_cash_pickup", src: "/game-references/blips/radar_cash_pickup.png" },
  bengkel: { id: 72, name: "radar_car_mod_shop", src: "/game-references/blips/radar_car_mod_shop.png" },
  showroom: { id: 831, name: "radar_car_showroom", src: "/game-references/blips/radar_car_showroom.png" },
  insurance: { id: 235, name: "radar_shield_cops", src: "/game-references/blips/radar_shield_cops.png" },
  garage: { id: 357, name: "radar_garage", src: "/game-references/blips/radar_garage.png" },
  spbu: { id: 361, name: "radar_jerry_can", src: "/game-references/blips/radar_jerry_can.png" },
  clothing: { id: 73, name: "radar_clothes_store", src: "/game-references/blips/radar_clothes_store.png" },
  shop: { id: 628, name: "radar_bat_cash_reg", src: "/game-references/blips/radar_bat_cash_reg.png" },
  pasar: { id: 374, name: "radar_business", src: "/game-references/blips/radar_business.png" },
  bus: { id: 513, name: "radar_bus", src: "/game-references/blips/radar_bus.png" },
  kurir: { id: 616, name: "radar_bat_truck", src: "/game-references/blips/radar_bat_truck.png" },
  miner: { id: 402, name: "radar_repair", src: "/game-references/blips/radar_repair.png" },
  lumber: { id: 141, name: "radar_hunting", src: "/game-references/blips/radar_hunting.png" },
  farmer: { id: 846, name: "radar_tractor", src: "/game-references/blips/radar_tractor.png" },
  rusun: { id: 267, name: "radar_property", src: "/game-references/blips/radar_property.png" },
  locker: { id: 473, name: "radar_warehouse", src: "/game-references/blips/radar_warehouse.png" },
  robbery: { id: 52, name: "radar_crim_holdups", src: "/game-references/blips/radar_crim_holdups.png" },
  carsteal: { id: 50, name: "radar_crim_carsteal", src: "/game-references/blips/radar_crim_carsteal.png" },
  heist: { id: 59, name: "radar_heist", src: "/game-references/blips/radar_heist.png" },
  gunShop: { id: 110, name: "radar_gun_shop", src: "/game-references/blips/radar_gun_shop.png" },
  barber: { id: 71, name: "radar_barber", src: "/game-references/blips/radar_barber.png" },
  tattoo: { id: 75, name: "radar_tattoo", src: "/game-references/blips/radar_tattoo.png" },
});

export function blipAssetUrl(typeKey) {
  const blip = BLIP_MAPPING[typeKey] || BLIP_MAPPING.gov;
  return new URL(blip.src.replace("/game-references/", "./"), import.meta.url).href;
}
