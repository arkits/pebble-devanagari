module.exports = [
  {
    "type": "heading",
    "defaultValue": "Janta"
  },
  {
    "type": "text",
    "defaultValue": "Choose the dial appearance. Changes are saved on the watch."
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Color scheme"
      },
      {
        "type": "select",
        "messageKey": "Theme",
        "label": "Theme",
        "defaultValue": 0,
        "options": [
          {
            "label": "Light — ivory dial",
            "value": 0
          },
          {
            "label": "Dark — black dial",
            "value": 1
          },
          {
            "label": "Saffron — golden dial",
            "value": 2
          },
          {
            "label": "Turquoise — aqua dial",
            "value": 3
          },
          {
            "label": "Burgundy — wine dial",
            "value": 4
          },
          {
            "label": "Navy — blue dial",
            "value": 5
          }
        ]
      }
    ]
  },
  {
    "type": "submit",
    "defaultValue": "Save theme"
  }
];
