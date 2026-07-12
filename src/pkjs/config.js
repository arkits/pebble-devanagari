module.exports = [
  {
    "type": "heading",
    "defaultValue": "Devanagari Dial"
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
